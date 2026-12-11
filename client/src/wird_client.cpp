#include "wird_client.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QProcess>
#include <QStandardPaths>

#include "protocol.h"
#include "data_paths.h"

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
        launchDaemon();
        scheduleRetry();
    });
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
