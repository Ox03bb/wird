#include <QFile>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "runtime_info.h"

namespace {

QJsonObject readMessage(QLocalSocket &socket)
{
    while (!socket.canReadLine()) {
        if (!socket.waitForReadyRead(3000))
            return {};
    }
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(socket.readLine(), &error);
    return error.error == QJsonParseError::NoError ? document.object() : QJsonObject{};
}

class DaemonProcess final
{
public:
    explicit DaemonProcess(const QString &dataDir)
    {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(QStringLiteral("WIRD_DATA_DIR"), dataDir);
        environment.insert(QStringLiteral("XDG_CONFIG_HOME"),
                           QDir(dataDir).filePath(QStringLiteral("config")));
        m_process.setProcessEnvironment(environment);
        m_process.start(QStringLiteral(WIRD_DAEMON_PATH));
        m_process.waitForStarted();
    }

    ~DaemonProcess()
    {
        if (m_process.state() != QProcess::NotRunning) {
            m_process.terminate();
            if (!m_process.waitForFinished(2000)) {
                m_process.kill();
                m_process.waitForFinished();
            }
        }
    }

    QProcess *process() { return &m_process; }

private:
    QProcess m_process;
};

RuntimeInfo readRuntime(const QString &path)
{
    RuntimeInfo info;
    QString error;
    RuntimeInfoStore::read(path, &info, &error);
    return info;
}

bool requestShutdown(const RuntimeInfo &runtime)
{
    QLocalSocket socket;
    socket.connectToServer(runtime.socketName);
    if (!socket.waitForConnected(3000))
        return false;
    socket.write(QJsonDocument(QJsonObject{{"id", 1}, {"type", "hello"},
                                           {"token", runtime.token}})
                     .toJson(QJsonDocument::Compact) + '\n');
    if (!readMessage(socket).value("ok").toBool())
        return false;
    socket.write(QJsonDocument(QJsonObject{{"id", 2}, {"type", "shutdown"}})
                     .toJson(QJsonDocument::Compact) + '\n');
    return readMessage(socket).value("ok").toBool();
}

} // namespace

class TstIpc : public QObject
{
    Q_OBJECT

private slots:
    void processIdentityDoesNotMisidentifyCaller()
    {
        QCOMPARE(RuntimeInfoStore::processIdentity(QCoreApplication::applicationPid()),
                 RuntimeInfoStore::ProcessIdentity::DifferentProcess);
        QCOMPARE(RuntimeInfoStore::processIdentity(-1),
                 RuntimeInfoStore::ProcessIdentity::Unknown);
    }

    void reusedPidWithNoDaemonSocketOnlyRemovesStaleFiles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));

        QLockFile hostProbe(QDir(appData).filePath(QStringLiteral("host-probe.lock")));
        QVERIFY(hostProbe.tryLock());
        qint64 currentPid = 0;
        QString lockHost;
        QString lockApp;
        QVERIFY(hostProbe.getLockInfo(&currentPid, &lockHost, &lockApp));
        QCOMPARE(currentPid, QCoreApplication::applicationPid());
        hostProbe.unlock();

        const QString lockPath = QDir(appData).filePath(QStringLiteral("daemon.lock"));
        QFile lockFile(lockPath);
        QVERIFY(lockFile.open(QIODevice::WriteOnly | QIODevice::Text));
        const QByteArray lockContents =
            QStringLiteral("%1\n%2\n%3\n")
                .arg(QCoreApplication::applicationPid())
                .arg(lockApp)
                .arg(lockHost)
                .toUtf8();
        QCOMPARE(lockFile.write(lockContents), qint64(lockContents.size()));
        lockFile.close();

        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        QFile runtimeFile(runtimePath);
        QVERIFY(runtimeFile.open(QIODevice::WriteOnly));
        runtimeFile.write(QJsonDocument(QJsonObject{
                              {"pid", QCoreApplication::applicationPid()},
                              {"socketName", "wird-stale-pid-test"},
                              {"socketPath", ""},
                              {"token", "stale-token"},
                              {"protocolVersion", 1},
                              {"daemonVersion", "0.3.0"}})
                              .toJson(QJsonDocument::Compact));
        runtimeFile.close();

        RuntimeInfoStore store(appData);
        QString error;
        QVERIFY2(store.acquire(&error), qPrintable(error));
        QVERIFY(!QFile::exists(runtimePath));
        QVERIFY(QFile::exists(lockPath));
        QCOMPARE(RuntimeInfoStore::processIdentity(QCoreApplication::applicationPid()),
                 RuntimeInfoStore::ProcessIdentity::DifferentProcess);
    }

    void authenticatedProtocolAndRevision()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        DaemonProcess daemon(appData);
        QVERIFY(daemon.process()->waitForStarted());
        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(runtimePath), 5000);

        RuntimeInfo runtime;
        QString error;
        QVERIFY2(RuntimeInfoStore::read(runtimePath, &runtime, &error), qPrintable(error));
        QLocalSocket socket;
        socket.connectToServer(runtime.socketName);
        QVERIFY(socket.waitForConnected(3000));

        socket.write(QJsonDocument(QJsonObject{{"id", 1}, {"type", "hello"},
                                               {"token", runtime.token}})
                         .toJson(QJsonDocument::Compact) + '\n');
        QJsonObject response = readMessage(socket);
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("result").toObject().value("protocolVersion").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 2}, {"type", "getState"}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 0);
        const QJsonObject snapshot = response.value("result").toObject();
        QVERIFY(snapshot.contains("metadata"));
        QVERIFY(snapshot.contains("progress"));
        QVERIFY(!snapshot.contains("ayahText"));

        socket.write(QJsonDocument(QJsonObject{{"id", 3}, {"type", "getAyah"},
                                               {"args", QJsonObject{{"surah", 1}, {"ayah", 1}}}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 0);
        QVERIFY(!response.value("result").toObject().value("text").toString().isEmpty());

        socket.write(QJsonDocument(QJsonObject{{"id", 4}, {"type", "command"},
                                               {"name", "setDailyGoal"},
                                               {"args", QJsonObject{{"value", 11}}}})
                         .toJson(QJsonDocument::Compact) + '\n');
        const QJsonObject first = readMessage(socket);
        const QJsonObject second = readMessage(socket);
        const QJsonObject event = first.value("type").toString() == QLatin1String("event")
            ? first : second;
        response = first.value("type").toString() == QLatin1String("event") ? second : first;
        QCOMPARE(event.value("name").toString(), QStringLiteral("stateChanged"));
        QCOMPARE(event.value("revision").toInt(), 1);
        const QJsonArray changes = event.value("payload").toObject()
                                       .value("changes").toArray();
        QCOMPARE(changes.size(), 1);
        QCOMPARE(changes.first().toObject().value("name").toString(),
                 QStringLiteral("goalChanged"));
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 5}, {"type", "command"},
                                               {"name", "setDailyGoal"},
                                               {"args", QJsonObject{{"value", 11}}}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 6}, {"type", "command"},
                                               {"name", "setDailyGoal"},
                                               {"args", QJsonObject{{"value", 0}}}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(!response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 7}, {"type", "command"},
                                               {"name", "unknownCommand"}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(!response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 8}, {"type", "command"},
                                               {"name", "setStyle"},
                                               {"args", QJsonObject{{"value", "brown"}}}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 9}, {"type", "command"},
                                               {"name", "previousAyah"}})
                         .toJson(QJsonDocument::Compact) + '\n');
        response = readMessage(socket);
        QVERIFY(response.value("ok").toBool());
        QCOMPARE(response.value("revision").toInt(), 1);

        socket.write(QJsonDocument(QJsonObject{{"id", 10}, {"type", "command"},
                                               {"name", "setStyle"},
                                               {"args", QJsonObject{{"value", "blue"}}}})
                         .toJson(QJsonDocument::Compact) + '\n');
        const QJsonObject settingsFirst = readMessage(socket);
        const QJsonObject settingsSecond = readMessage(socket);
        const QJsonObject settingsEvent =
            settingsFirst.value("type").toString() == QLatin1String("event")
                ? settingsFirst : settingsSecond;
        const QJsonObject settingsResponse =
            settingsFirst.value("type").toString() == QLatin1String("event")
                ? settingsSecond : settingsFirst;
        QCOMPARE(settingsEvent.value("revision").toInt(), 2);
        QCOMPARE(settingsEvent.value("payload").toObject()
                     .value("changes").toArray().first().toObject().value("name").toString(),
                 QStringLiteral("settingsChanged"));
        QVERIFY(settingsResponse.value("ok").toBool());
        QCOMPARE(settingsResponse.value("revision").toInt(), 2);

#ifdef Q_OS_UNIX
        const QFile::Permissions permissions = QFile::permissions(runtimePath);
        QVERIFY(!(permissions & QFileDevice::ReadGroup));
        QVERIFY(!(permissions & QFileDevice::ReadOther));
        const QFile::Permissions socketPermissions = QFile::permissions(runtime.socketPath);
        QVERIFY(!(socketPermissions & QFileDevice::ReadGroup));
        QVERIFY(!(socketPermissions & QFileDevice::ReadOther));
#endif

        socket.write(QJsonDocument(QJsonObject{{"id", 11}, {"type", "shutdown"}})
                         .toJson(QJsonDocument::Compact) + '\n');
        QVERIFY(readMessage(socket).value("ok").toBool());
        QVERIFY(daemon.process()->waitForFinished(5000));
        QCOMPARE(daemon.process()->exitCode(), 0);
        QVERIFY(!QFile::exists(runtimePath));
    }

    void unauthenticatedConnectionsCannotRead()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        DaemonProcess daemon(appData);
        QVERIFY(daemon.process()->waitForStarted());
        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(runtimePath), 5000);
        const RuntimeInfo runtime = readRuntime(runtimePath);
        QLocalSocket socket;
        socket.connectToServer(runtime.socketName);
        QVERIFY(socket.waitForConnected(3000));
        socket.write(QJsonDocument(QJsonObject{{"id", 1}, {"type", "getState"}})
                         .toJson(QJsonDocument::Compact) + '\n');
        const QJsonObject response = readMessage(socket);
        QVERIFY(!response.value("ok").toBool());
        QVERIFY(response.value("error").toString().contains(QStringLiteral("hello")));
    }

    void activeDaemonIsSingleInstance()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        DaemonProcess daemon(appData);
        QVERIFY(daemon.process()->waitForStarted());
        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(runtimePath), 5000);
        RuntimeInfo runtime;
        QString error;
        QVERIFY2(RuntimeInfoStore::read(runtimePath, &runtime, &error), qPrintable(error));

        DaemonProcess duplicate(appData);
        QVERIFY(duplicate.process()->waitForStarted());
        QVERIFY(duplicate.process()->waitForFinished(3000));
        QCOMPARE(duplicate.process()->exitCode(), 2);
        QVERIFY(daemon.process()->state() != QProcess::NotRunning);
        QVERIFY(requestShutdown(runtime));
        QVERIFY(daemon.process()->waitForFinished(5000));
    }

    void staleRuntimeAndSocketAreReplacedAfterCrash()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        RuntimeInfo oldRuntime;
        {
            DaemonProcess crashed(appData);
            QVERIFY(crashed.process()->waitForStarted());
            QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(runtimePath), 5000);
            QString error;
            QVERIFY2(RuntimeInfoStore::read(runtimePath, &oldRuntime, &error), qPrintable(error));
            crashed.process()->kill();
            QVERIFY(crashed.process()->waitForFinished(3000));
        }

        DaemonProcess replacement(appData);
        QVERIFY(replacement.process()->waitForStarted());
        RuntimeInfo newRuntime;
        const auto runtimeReplaced = [&] {
            QString error;
            return RuntimeInfoStore::read(runtimePath, &newRuntime, &error)
                && newRuntime.token != oldRuntime.token;
        };
        QTRY_VERIFY_WITH_TIMEOUT(runtimeReplaced(), 5000);
        QVERIFY(requestShutdown(newRuntime));
        QVERIFY(replacement.process()->waitForFinished(5000));
    }
};

QTEST_GUILESS_MAIN(TstIpc)
#include "tst_ipc.moc"
