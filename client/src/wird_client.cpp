#include "wird_client.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QVersionNumber>
#include <QUrl>

#include "protocol.h"
#include "data_paths.h"

#ifndef WIRD_VERSION
#define WIRD_VERSION "0.0.0"
#endif

namespace {

bool startupUpdateCheckStarted = false;

QVersionNumber parseReleaseVersion(QString value)
{
    if (value.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        value.remove(0, 1);
    if (!QRegularExpression(QStringLiteral("^[0-9]+(\\.[0-9]+)*$")).match(value).hasMatch())
        return {};
    return QVersionNumber::fromString(value);
}

}

WirdClient::WirdClient(QObject *parent)
    : QObject(parent), m_ipc(this), m_progress(this), m_settings(this), m_quran(this),
      m_reminder(this)
{
    m_retryTimer.setSingleShot(true);
    connect(&m_retryTimer, &QTimer::timeout, this, &WirdClient::attemptConnection);
    connect(&m_ipc, &IpcClient::connected, this, &WirdClient::handleConnected);
    connect(&m_ipc, &IpcClient::disconnected, this, &WirdClient::handleDisconnect);
    connect(&m_ipc, &IpcClient::messageReceived, this, &WirdClient::handleMessage);
    connect(&m_ipc, &IpcClient::errorOccurred, this, [this](const QString &message) {
        setError(message);
        if (m_loading) {
            m_loading = false;
            emit loadingChanged();
        }
        launchDaemon();
        scheduleRetry();
    });
    connect(&m_updateProcess, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
        if (exitCode != 0 || exitStatus != QProcess::NormalExit) {
            const QString output = QString::fromLocal8Bit(m_updateProcess.readAllStandardError()).trimmed();
            finishUpdate(false, output.isEmpty()
                                    ? QStringLiteral("تعذّر تثبيت التحديث.")
                                    : QStringLiteral("تعذّر تثبيت التحديث: %1").arg(output));
            return;
        }

        if (!restartIntegration()) {
            finishUpdate(false, QStringLiteral(
                "تم تثبيت التحديث، لكن تعذّر إعادة تشغيل بيئة سطح المكتب تلقائيًا. أعد تشغيلها يدويًا."));
            return;
        }
        finishUpdate(true, QStringLiteral("تم التحديث وإعادة التشغيل."));
    });
    connect(&m_updateProcess, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            finishUpdate(false, QStringLiteral("تعذّر تشغيل أداة تثبيت التحديث."));
    });

    const QString configuredDaemon = qEnvironmentVariable("WIRD_DAEMON_PATH");
    if (!configuredDaemon.isEmpty()) {
        QDir prefix(QFileInfo(configuredDaemon).absolutePath());
        if (prefix.cdUp() && prefix.cdUp()) {
            m_installationPrefix = QDir::cleanPath(prefix.absolutePath());
            const QString plasmaMarker = m_installationPrefix + QStringLiteral("/.wird-plasma-install");
            const QString quickshellMarker = m_installationPrefix + QStringLiteral("/.wird-end4pc-install");
            QFile marker(plasmaMarker);
            if (marker.open(QIODevice::ReadOnly)
                && marker.readAll() == QByteArrayLiteral("wird-plasma-install-v1\n")) {
                m_integration = QStringLiteral("plasma");
            } else {
                marker.setFileName(quickshellMarker);
                if (marker.open(QIODevice::ReadOnly)
                    && marker.readAll() == QByteArrayLiteral("wird-end4pC-runtime-v1\n")) {
                    m_integration = QStringLiteral("quickshell");
                }
            }
        }
    }
    const QString hostExecutable =
        QFileInfo(QCoreApplication::applicationFilePath()).fileName().toLower();
    const bool widgetHost =
        (m_integration == QLatin1String("plasma")
         && hostExecutable == QLatin1String("plasmashell"))
        || (m_integration == QLatin1String("quickshell")
            && hostExecutable == QLatin1String("quickshell"));
    m_updateSupported = widgetHost
        && QFileInfo(m_installationPrefix).isDir()
        && QFileInfo(m_installationPrefix).isWritable();
    m_updateStatus = m_updateSupported
        ? QStringLiteral("لم يتم التحقق من وجود تحديثات بعد.")
        : QStringLiteral("تحديثات الإصدارات غير متاحة لهذا التثبيت.");
}

WirdClient::~WirdClient()
{
    disconnect(&m_ipc, nullptr, this, nullptr);
}

void WirdClient::start()
{
    if (m_started)
        return;
    m_started = true;
    QTimer::singleShot(0, this, &WirdClient::attemptConnection);
    if (m_updateSupported && !startupUpdateCheckStarted) {
        startupUpdateCheckStarted = true;
        checkForUpdates(true);
    }
}

void WirdClient::retryConnection()
{
    m_retryTimer.stop();
    m_retryCount = 0;
    m_spawnCooldown.invalidate();
    attemptConnection();
}

void WirdClient::shutdownDaemon()
{
    m_started = false;
    m_retryTimer.stop();
    send(QJsonObject{{"type", QString::fromLatin1(Wird::Protocol::Shutdown)}},
         [this](const QJsonObject &response) {
        emit shutdownFinished(response.value("ok").toBool());
    });
}

void WirdClient::checkForUpdates()
{
    checkForUpdates(false);
}

void WirdClient::checkForUpdates(bool notifyOnAvailable)
{
    if (!m_updateSupported) {
        m_updateStatus = QStringLiteral("تحديثات الإصدارات غير متاحة لهذا التثبيت.");
        emit updateStateChanged();
        return;
    }
    if (m_checkingUpdates || m_installingUpdate)
        return;

    m_checkingUpdates = true;
    m_updateStatus = QStringLiteral("جارٍ التحقق من التحديثات…");
    emit updateStateChanged();

    QNetworkRequest request(QUrl(QStringLiteral(
        "https://api.github.com/repos/Ox03bb/wird/releases/latest")));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Wird/%1").arg(QStringLiteral(WIRD_VERSION)));
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    request.setTransferTimeout(15000);
#endif
    auto *reply = m_updateNetwork.get(request);
    QTimer::singleShot(15000, reply, [reply] {
        if (reply->isRunning())
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, notifyOnAvailable] {
        const QByteArray response = reply->readAll();
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        reply->deleteLater();
        m_checkingUpdates = false;

        if (networkError != QNetworkReply::NoError) {
            m_updateStatus = QStringLiteral("تعذّر الاتصال بـ GitHub للتحقق من التحديثات.");
            qWarning() << "Wird release check failed:" << networkErrorText;
            emit updateStateChanged();
            if (m_installRequested)
                m_installRequested = false;
            return;
        }

        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(response, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            m_updateStatus = QStringLiteral("استجابة إصدارات GitHub غير صالحة.");
            qWarning() << "Wird release metadata is invalid:" << parseError.errorString();
            emit updateStateChanged();
            m_installRequested = false;
            return;
        }

        const QJsonObject release = document.object();
        const QString tag = release.value(QStringLiteral("tag_name")).toString();
        const QVersionNumber latest = parseReleaseVersion(tag);
        const QVersionNumber current = parseReleaseVersion(QStringLiteral(WIRD_VERSION));
        if (latest.isNull() || current.isNull()) {
            m_updateStatus = QStringLiteral("تعذّر قراءة رقم إصدار وِرْد.");
            qWarning() << "Invalid Wird release version:" << tag;
            emit updateStateChanged();
            m_installRequested = false;
            return;
        }

        if (QVersionNumber::compare(latest, current) <= 0) {
            m_updateAvailable = false;
            m_latestVersion = tag;
            m_assetUrl.clear();
            m_updateStatus = QStringLiteral("لديك أحدث إصدار (%1).").arg(tag);
            emit updateStateChanged();
            m_installRequested = false;
            return;
        }

        QString architecture = QSysInfo::currentCpuArchitecture();
        if (architecture == QLatin1String("arm64"))
            architecture = QStringLiteral("aarch64");
        const QString assetName = QStringLiteral("wird-linux-%1-%2.tar.gz")
                                      .arg(architecture, m_integration);
        const QJsonArray assets = release.value(QStringLiteral("assets")).toArray();
        QUrl assetUrl;
        for (const QJsonValue &value : assets) {
            const QJsonObject asset = value.toObject();
            if (asset.value(QStringLiteral("name")).toString() == assetName) {
                assetUrl = QUrl(asset.value(QStringLiteral("browser_download_url")).toString());
                break;
            }
        }

        if (!assetUrl.isValid() || assetUrl.scheme() != QLatin1String("https")
            || assetUrl.host() != QLatin1String("github.com")
            || !assetUrl.path().startsWith(QStringLiteral("/Ox03bb/wird/releases/download/"))) {
            m_updateAvailable = false;
            m_latestVersion = tag;
            m_assetUrl.clear();
            m_updateStatus = QStringLiteral("يتوفر إصدار %1، لكن ملف التثبيت غير متاح لهذا النظام.")
                                .arg(tag);
            emit updateStateChanged();
            m_installRequested = false;
            return;
        }

        m_updateAvailable = true;
        m_latestVersion = tag;
        m_assetUrl = assetUrl.toString();
        m_updateStatus = QStringLiteral("يتوفر تحديث جديد: %1").arg(tag);
        emit updateStateChanged();
        if (notifyOnAvailable)
            notifyUpdateAvailable();
        if (m_installRequested)
            downloadUpdate();
    });
}

void WirdClient::installUpdate()
{
    if (!m_updateSupported || m_installingUpdate || m_checkingUpdates)
        return;
    m_installRequested = true;
    checkForUpdates(false);
}

void WirdClient::downloadUpdate()
{
    if (m_assetUrl.isEmpty()) {
        m_installRequested = false;
        return;
    }

    m_installRequested = false;
    m_installingUpdate = true;
    m_archiveWriteFailed = false;
    m_updateStatus = QStringLiteral("جارٍ تنزيل التحديث %1…").arg(m_latestVersion);
    emit updateStateChanged();

    m_updateArchive = new QTemporaryFile(
        QDir::temp().filePath(QStringLiteral("wird-update-XXXXXX.tar.gz")), this);
    m_updateArchive->setAutoRemove(true);
    if (!m_updateArchive->open()) {
        finishUpdate(false, QStringLiteral("تعذّر إنشاء ملف مؤقت لتنزيل التحديث."));
        return;
    }

    QNetworkRequest request{QUrl(m_assetUrl)};
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    request.setTransferTimeout(60000);
#endif
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    auto *reply = m_updateNetwork.get(request);
    QTimer::singleShot(60000, reply, [reply] {
        if (reply->isRunning())
            reply->abort();
    });
    connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
        if (!m_updateArchive || m_archiveWriteFailed)
            return;
        const QByteArray data = reply->readAll();
        constexpr qint64 maximumArchiveBytes = 512LL * 1024 * 1024;
        if (m_updateArchive->size() + data.size() > maximumArchiveBytes
            || m_updateArchive->write(data) != data.size()) {
            m_archiveWriteFailed = true;
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        const QByteArray remaining = reply->readAll();
        if (!remaining.isEmpty() && m_updateArchive && !m_archiveWriteFailed) {
            constexpr qint64 maximumArchiveBytes = 512LL * 1024 * 1024;
            if (m_updateArchive->size() + remaining.size() > maximumArchiveBytes
                || m_updateArchive->write(remaining) != remaining.size()) {
                m_archiveWriteFailed = true;
            }
        }
        const QNetworkReply::NetworkError networkError = reply->error();
        const QString networkErrorText = reply->errorString();
        reply->deleteLater();
        if (networkError != QNetworkReply::NoError || m_archiveWriteFailed
            || !m_updateArchive || !m_updateArchive->flush()) {
            finishUpdate(false, QStringLiteral("تعذّر تنزيل ملف التحديث: %1")
                                    .arg(networkErrorText));
            return;
        }
        m_updateArchive->close();
        installDownloadedUpdate();
    });
}

void WirdClient::installDownloadedUpdate()
{
    if (!m_connected) {
        finishUpdate(false, QStringLiteral("الخدمة غير متصلة؛ أعد المحاولة بعد اتصال وِرْد."));
        return;
    }

    m_updateStatus = QStringLiteral("جارٍ إيقاف الخدمة لتثبيت التحديث…");
    emit updateStateChanged();
    disconnect(m_updateShutdownConnection);
    m_updateShutdownConnection = connect(
        this, &WirdClient::shutdownFinished, this, [this](bool ok) {
            disconnect(m_updateShutdownConnection);
            m_updateShutdownConnection = {};
            if (!ok) {
                finishUpdate(false, QStringLiteral("تعذّر إيقاف خدمة وِرْد للتحديث."));
                return;
            }

            const QString updater = QDir(m_installationPrefix).filePath(
                QStringLiteral("libexec/wird/wird-update-runtime"));
            m_updateProcess.setProgram(updater);
            m_updateProcess.setArguments(
                {m_integration, m_installationPrefix, m_updateArchive->fileName()});
            m_updateProcess.start();
        });
    QTimer::singleShot(7000, this, [this] {
        if (m_installingUpdate && m_updateProcess.state() == QProcess::NotRunning
            && m_updateShutdownConnection) {
            disconnect(m_updateShutdownConnection);
            m_updateShutdownConnection = {};
            finishUpdate(false, QStringLiteral("انتهت مهلة إيقاف الخدمة للتحديث."));
        }
    });
    shutdownDaemon();
}

void WirdClient::finishUpdate(bool success, const QString &message)
{
    m_installingUpdate = false;
    m_installRequested = false;
    m_updateStatus = message;
    emit updateStateChanged();

    if (m_updateArchive) {
        m_updateArchive->remove();
        m_updateArchive->deleteLater();
        m_updateArchive = nullptr;
    }
    if (!success)
        start();
}

bool WirdClient::restartIntegration()
{
    const QString program = QCoreApplication::applicationFilePath();
    if (program.isEmpty())
        return false;

    if (m_integration == QLatin1String("plasma"))
        return QProcess::startDetached(program, {QStringLiteral("--replace")});

    QStringList arguments = QCoreApplication::arguments();
    if (!arguments.isEmpty())
        arguments.removeFirst();
    qint64 processId = 0;
    if (!QProcess::startDetached(program, arguments, QDir::currentPath(), &processId))
        return false;
    QTimer::singleShot(1000, QCoreApplication::instance(), [] {
        QCoreApplication::quit();
    });
    return true;
}

void WirdClient::notifyUpdateAvailable()
{
    const QString notifySend = QStandardPaths::findExecutable(QStringLiteral("notify-send"));
    if (notifySend.isEmpty()) {
        qWarning() << "Wird update is available, but notify-send is unavailable";
        return;
    }
    if (!QProcess::startDetached(
            notifySend,
            {QStringLiteral("وِرْد"),
             QStringLiteral("يتوفر تحديث جديد (%1). افتح إعدادات وِرْد لتثبيته.")
                 .arg(m_latestVersion)})) {
        qWarning() << "Could not display Wird update notification";
    }
}

QString WirdClient::runtimePath() const
{
    const QString dataPath = qEnvironmentVariable(
        "WIRD_DATA_DIR", Wird::appDataLocation());
    return QDir(dataPath).filePath(QStringLiteral("runtime.json"));
}

QString WirdClient::daemonPath() const
{
    QStringList candidates;
    const QString configured = qEnvironmentVariable("WIRD_DAEMON_PATH");
    if (!configured.isEmpty())
        candidates.append(configured);
#ifdef WIRD_DAEMON_DEV_PATH
    candidates.append(QStringLiteral(WIRD_DAEMON_DEV_PATH));
#endif
#ifdef WIRD_DAEMON_INSTALL_PATH
    candidates.append(QStringLiteral(WIRD_DAEMON_INSTALL_PATH));
#endif
#ifdef Q_OS_WIN
    const QString executable = QStringLiteral("wird-daemon.exe");
#else
    const QString executable = QStringLiteral("wird-daemon");
#endif
    candidates.append(QDir(QCoreApplication::applicationDirPath()).filePath(executable));
#ifdef Q_OS_MACOS
    candidates.append(QDir(QCoreApplication::applicationDirPath())
                          .filePath(QStringLiteral("../Helpers/%1").arg(executable)));
#elif defined(Q_OS_LINUX)
    candidates.append(QDir(QCoreApplication::applicationDirPath())
                          .filePath(QStringLiteral("../libexec/wird/%1").arg(executable)));
    candidates.append(QStringLiteral("/usr/libexec/wird/%1").arg(executable));
#elif defined(Q_OS_WIN)
    candidates.append(QDir(QCoreApplication::applicationDirPath())
                          .filePath(QStringLiteral("../bin/%1").arg(executable)));
#endif
    const QString inPath = QStandardPaths::findExecutable(executable);
    if (!inPath.isEmpty())
        candidates.append(inPath);
    for (const QString &candidate : std::as_const(candidates))
        if (QFileInfo::exists(candidate) && QFileInfo(candidate).isExecutable())
            return candidate;
    return {};
}

void WirdClient::attemptConnection()
{
    if (!m_started || m_ipc.state() != QLocalSocket::UnconnectedState)
        return;

    QFile file(runtimePath());
    if (!file.open(QIODevice::ReadOnly)) {
        launchDaemon();
        scheduleRetry();
        return;
    }
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(QStringLiteral("Daemon runtime metadata is invalid"));
        launchDaemon();
        scheduleRetry();
        return;
    }
    const QJsonObject runtime = document.object();
    const QString socketName = runtime.value("socketName").toString();
    m_token = runtime.value("token").toString();
    m_expectedDaemonPid = runtime.value("pid").toInteger();
    m_expectedDaemonVersion = runtime.value("daemonVersion").toString();
    if (socketName.isEmpty() || m_token.isEmpty()) {
        setError(QStringLiteral("Daemon runtime metadata is incomplete"));
        launchDaemon();
        scheduleRetry();
        return;
    }
    m_ipc.connectToServer(socketName);
}

void WirdClient::launchDaemon()
{
    if (m_spawnCooldown.isValid() && m_spawnCooldown.elapsed() < 2000)
        return;
    m_spawnCooldown.start();
    const QString binary = daemonPath();
    if (binary.isEmpty()) {
        setError(QStringLiteral("Could not locate wird-daemon; set WIRD_DAEMON_PATH"));
        return;
    }
    qint64 processId = 0;
    if (!QProcess::startDetached(binary, {}, QCoreApplication::applicationDirPath(), &processId)) {
        setError(QStringLiteral("Could not start wird-daemon at %1").arg(binary));
        return;
    }
}

void WirdClient::handleConnected()
{
    m_retryCount = 0;
    const QJsonObject hello{{"type", QString::fromLatin1(Wird::Protocol::Hello)},
                            {"token", m_token},
                            {"client", QStringLiteral("app")},
                            {"clientVersion", QCoreApplication::applicationVersion()}};
    send(hello, [this](const QJsonObject &response) {
        if (!response.value("ok").toBool()) {
            setError(response.value("error").toString(QStringLiteral("Daemon hello failed")));
            m_ipc.disconnectFromServer();
            return;
        }
        const QJsonObject result = response.value("result").toObject();
        if (result.value("protocolVersion").toInt() != Wird::Protocol::Version) {
            setError(QStringLiteral("Daemon protocol mismatch; replacing the daemon"));
            send(QJsonObject{{"type", QString::fromLatin1(Wird::Protocol::Shutdown)}},
                 [this](const QJsonObject &) {
                m_ipc.disconnectFromServer();
                scheduleRetry(300);
            });
            return;
        }
        const QString executable = QFileInfo(result.value("execPath").toString()).fileName();
        const bool validExecutable = executable.compare(QStringLiteral("wird-daemon"),
                                                         Qt::CaseInsensitive) == 0
            || executable.compare(QStringLiteral("wird-daemon.exe"),
                                  Qt::CaseInsensitive) == 0;
        if (result.value("pid").toInteger() != m_expectedDaemonPid || !validExecutable
            || result.value("daemonVersion").toString() != m_expectedDaemonVersion) {
            setError(QStringLiteral("Daemon identity does not match runtime metadata"));
            m_ipc.disconnectFromServer();
            return;
        }
        requestSnapshot();
    });
}

qint64 WirdClient::send(QJsonObject message, ReplyHandler handler)
{
    const qint64 id = m_nextId++;
    message.insert(QStringLiteral("id"), id);
    if (handler) {
        m_handlers.insert(id, std::move(handler));
        QTimer::singleShot(5000, this, [this, id] {
            if (!m_handlers.contains(id))
                return;
            m_handlers.remove(id);
            setError(QStringLiteral("Daemon request timed out"));
            m_ipc.disconnectFromServer();
        });
    }
    m_ipc.send(message);
    return id;
}

void WirdClient::handleMessage(const QJsonObject &message)
{
    if (message.value("type").toString() == QLatin1String(Wird::Protocol::Event)) {
        const QString name = message.value("name").toString();
        const qint64 revision = message.value("revision").toInteger();
        if (name == QLatin1String("reminderDue")) {
            if (revision == m_revision)
                emit m_reminder.due(message.value("payload").toObject().toVariantMap());
            else
                requestSnapshot();
            return;
        }
        if (name == QLatin1String("stateChanged")) {
            if (revision == m_revision + 1) {
                const QJsonObject payload = message.value("payload").toObject();
                applySnapshot(payload.value("state").toObject(),
                              payload.value("details").toObject());
                m_revision = revision;
            } else if (revision > m_revision) {
                requestSnapshot();
            }
        }
        return;
    }

    const qint64 id = message.value("id").toInteger(-1);
    auto it = m_handlers.find(id);
    if (it == m_handlers.end())
        return;
    ReplyHandler handler = std::move(it.value());
    m_handlers.erase(it);
    handler(message);
}

void WirdClient::requestSnapshot()
{
    if (m_snapshotInFlight || m_ipc.state() != QLocalSocket::ConnectedState)
        return;
    m_snapshotInFlight = true;
    send(QJsonObject{{"type", QString::fromLatin1(Wird::Protocol::GetState)}},
         [this](const QJsonObject &response) {
        m_snapshotInFlight = false;
        if (!response.value("ok").toBool()) {
            setError(response.value("error").toString(QStringLiteral("State request failed")));
            m_ipc.disconnectFromServer();
            return;
        }
        const QJsonObject snapshot = response.value("result").toObject();
        applySnapshot(snapshot);
        m_revision = snapshot.value("revision").toInteger();
        m_retryCount = 0;
        if (!m_connected) {
            m_connected = true;
            emit connectedChanged();
        }
        if (m_loading) {
            m_loading = false;
            emit loadingChanged();
        }
        setError({});
    });
}

void WirdClient::applySnapshot(const QJsonObject &snapshot, const QJsonObject &details)
{
    m_quran.applyState(snapshot);
    m_progress.applyState(snapshot, details);
    m_settings.applyState(snapshot);
    const int surah = m_progress.currentSurah();
    const int ayah = m_progress.currentAyah();
    m_quran.prefetch(surah, ayah);
    if (ayah < m_quran.ayahCount(surah))
        m_quran.prefetch(surah, ayah + 1);
}

void WirdClient::command(const QString &name, const QJsonObject &args,
                         std::function<void(bool, const QJsonObject &)> callback)
{
    QJsonObject message{{"type", QString::fromLatin1(Wird::Protocol::Command)},
                        {"name", name},
                        {"args", args}};
    send(message, [this, callback = std::move(callback)](const QJsonObject &response) {
        const bool ok = response.value("ok").toBool();
        if (!ok) {
            setError(response.value("error").toString(QStringLiteral("Command failed")));
        } else {
            const qint64 responseRevision = response.value("revision").toInteger();
            if (responseRevision > m_revision)
                requestSnapshot();
            setError({});
        }
        if (callback)
            callback(ok, response.value("result").toObject());
    });
}

void WirdClient::getAyah(int surah, int ayah)
{
    send(QJsonObject{{"type", QString::fromLatin1(Wird::Protocol::GetAyah)},
                     {"args", QJsonObject{{"surah", surah}, {"ayah", ayah}}}},
         [this, surah, ayah](const QJsonObject &response) {
        if (response.value("ok").toBool()) {
            m_quran.cacheAyah(response.value("result").toObject());
            setError({});
        } else {
            const QString error = response.value("error").toString(
                QStringLiteral("Ayah request failed"));
            m_quran.failAyah(surah, ayah, error);
            setError(error);
        }
    });
}

void WirdClient::handleDisconnect()
{
    m_snapshotInFlight = false;
    m_quran.resetInFlight();
    if (m_loading) {
        m_loading = false;
        emit loadingChanged();
    }
    if (m_connected) {
        m_connected = false;
        emit connectedChanged();
    }
    m_handlers.clear();
    if (m_started)
        scheduleRetry();
}

void WirdClient::scheduleRetry(int delay)
{
    if (m_retryTimer.isActive())
        return;
    static const int delays[] = {100, 250, 500, 1000, 2000};
    const int selected = delay >= 0 ? delay : delays[qMin(m_retryCount, 4)];
    ++m_retryCount;
    m_retryTimer.start(selected);
}

void WirdClient::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    emit errorChanged();
}
