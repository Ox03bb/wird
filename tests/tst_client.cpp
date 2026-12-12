#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>

#include "wird_client.h"

namespace {

QJsonObject readJsonLine(QLocalSocket &socket)
{
    while (!socket.canReadLine()) {
        if (!socket.waitForReadyRead(3000))
            return {};
    }
    return QJsonDocument::fromJson(socket.readLine()).object();
}

class FakeDaemon final : public QObject
{
public:
    bool listen(const QString &name)
    {
        connect(&m_server, &QLocalServer::newConnection, this, [this] {
            m_socket = m_server.nextPendingConnection();
            connect(m_socket, &QLocalSocket::readyRead, this, [this] { readRequests(); });
        });
        return m_server.listen(name);
    }

    int stateRequests() const { return m_stateRequests; }
    void failNextAyah() { m_failNextAyah = true; }
    void failHello() { m_failHello = true; }

    void sendRevisionGap()
    {
        const QJsonObject event{
            {"type", "event"},
            {"name", "stateChanged"},
            {"revision", 2},
            {"payload", QJsonObject{{"state", snapshot(2, 2)}, {"details", QJsonObject{}}}}};
        write(event);
    }

private:
    static QJsonObject snapshot(int revision, int ayah)
    {
        const QJsonObject surah{{"number", 1}, {"name", "الفاتحة"}, {"ayahCount", 7}};
        const QJsonObject metadata{{"surahs", QJsonArray{surah}},
                                   {"totalAyahs", 7},
                                   {"error", ""}};
        const QJsonObject progress{
            {"accounts", QJsonArray{QJsonObject{{"name", "test"}}}},
            {"activeAccount", 0},
            {"accountName", "test"},
            {"accountCount", 1},
            {"readCounts", QJsonArray{0}},
            {"totalRead", 0},
            {"totalAyahs", 7},
            {"completedSurahs", 0},
            {"readToday", 0},
            {"streak", 0},
            {"bestStreak", 0},
            {"readingDays", 0},
            {"averagePerReadingDay", 0},
            {"history", QJsonArray{}}};
        const QJsonObject goal{{"value", 1}, {"maximum", 7}, {"unit", "ayah"}};
        const QJsonObject settings{
            {"style", "brown"}, {"mode", "auto"}, {"fontSize", "m"},
            {"surahsView", "list"}, {"reminderEnabled", false},
            {"reminderHour", 20}, {"reminderMinute", 0}};
        return QJsonObject{{"revision", revision},
                           {"metadata", metadata},
                           {"position", QJsonObject{{"surah", 1}, {"ayah", ayah}}},
                           {"progress", progress},
                           {"goal", goal},
                           {"settings", settings}};
    }

    void readRequests()
    {
        m_buffer.append(m_socket->readAll());
        while (true) {
            const qsizetype newline = m_buffer.indexOf('\n');
            if (newline < 0)
                return;
            const QJsonObject request =
                QJsonDocument::fromJson(m_buffer.left(newline)).object();
            m_buffer.remove(0, newline + 1);
            const qint64 id = request.value("id").toInteger();
            const QString type = request.value("type").toString();
            if (type == QLatin1String("hello")) {
                if (m_failHello) {
                    write(QJsonObject{{"id", id}, {"ok", false}, {"revision", 0},
                                      {"error", "Authentication failed"}});
                } else {
                    respond(id, 0, QJsonObject{{"protocolVersion", 1},
                                               {"daemonVersion", "0.3.0"},
                                               {"pid", QCoreApplication::applicationPid()},
                                               {"execPath", "/tmp/wird-daemon"}});
                }
            } else if (type == QLatin1String("getState")) {
                ++m_stateRequests;
                const int revision = m_stateRequests == 1 ? 0 : 2;
                respond(id, revision, snapshot(revision, revision == 0 ? 1 : 3));
            } else if (type == QLatin1String("getAyah")) {
                const QJsonObject args = request.value("args").toObject();
                if (m_failNextAyah) {
                    m_failNextAyah = false;
                    write(QJsonObject{{"id", id}, {"ok", false}, {"revision", 2},
                                      {"error", "temporary failure"}});
                    continue;
                }
                respond(id, 0, QJsonObject{{"surah", args.value("surah")},
                                           {"ayah", args.value("ayah")},
                                           {"text", "ayah"},
                                           {"bismillah", ""},
                                           {"surahName", "الفاتحة"},
                                           {"ayahCount", 7}});
            }
        }
    }

    void respond(qint64 id, qint64 revision, const QJsonObject &result)
    {
        write(QJsonObject{{"id", id}, {"ok", true}, {"revision", revision},
                          {"result", result}});
    }

    void write(const QJsonObject &message)
    {
        if (m_socket)
            m_socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    }

    QLocalServer m_server;
    QLocalSocket *m_socket = nullptr;
    QByteArray m_buffer;
    int m_stateRequests = 0;
    bool m_failNextAyah = false;
    bool m_failHello = false;
};

class ScopedEnvironment final
{
public:
    ScopedEnvironment(const char *name, const QByteArray &value)
        : m_name(name), m_wasSet(qEnvironmentVariableIsSet(name)), m_old(qgetenv(name))
    {
        qputenv(name, value);
    }
    ~ScopedEnvironment()
    {
        if (m_wasSet)
            qputenv(m_name.constData(), m_old);
        else
            qunsetenv(m_name.constData());
    }

private:
    QByteArray m_name;
    bool m_wasSet;
    QByteArray m_old;
};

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

} // namespace

class TstClient : public QObject
{
    Q_OBJECT

private slots:
    void releaseUpdatesAreDisabledWithoutAnIntegration()
    {
        ScopedEnvironment daemonPath("WIRD_DAEMON_PATH", QByteArray{});
        WirdClient client;
        QVERIFY(!client.updateSupported());
        client.checkForUpdates();
        QVERIFY(!client.checkingUpdates());
        QVERIFY(!client.updateAvailable());
    }

    void showsConnectionFailureAfterRejectedHandshake()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        ScopedEnvironment dataDir("WIRD_DATA_DIR", appData.toUtf8());

        const QString socketName = QStringLiteral("wird-auth-test-%1")
                                       .arg(QUuid::createUuid().toString(QUuid::Id128));
        FakeDaemon daemon;
        daemon.failHello();
        QVERIFY(daemon.listen(socketName));
        QFile runtimeFile(QDir(appData).filePath(QStringLiteral("runtime.json")));
        QVERIFY(runtimeFile.open(QIODevice::WriteOnly));
        runtimeFile.write(QJsonDocument(QJsonObject{
                              {"pid", QCoreApplication::applicationPid()},
                              {"socketName", socketName},
                              {"token", "test-token"},
                              {"daemonVersion", "0.3.0"}})
                              .toJson(QJsonDocument::Compact));
        runtimeFile.close();

        WirdClient client;
        client.start();
        QTRY_VERIFY_WITH_TIMEOUT(!client.loading(), 3000);
        QVERIFY(!client.connected());
        QCOMPARE(client.error(), QStringLiteral("Authentication failed"));
    }

    void startsDaemonWhenMissing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        ScopedEnvironment dataDir("WIRD_DATA_DIR", appData.toUtf8());

        WirdClient client;
        client.start();
        QTRY_VERIFY_WITH_TIMEOUT(client.connected(), 5000);
        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        QVERIFY(QFile::exists(runtimePath));

        QSignalSpy shutdownSpy(&client, &WirdClient::shutdownFinished);
        client.shutdownDaemon();
        QTRY_COMPARE_WITH_TIMEOUT(shutdownSpy.count(), 1, 3000);
        QVERIFY(shutdownSpy.takeFirst().at(0).toBool());
        QTRY_VERIFY_WITH_TIMEOUT(!QFile::exists(runtimePath), 3000);
    }

    void resynchronizesWhenRevisionHasGap()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        ScopedEnvironment dataDir("WIRD_DATA_DIR", appData.toUtf8());

        const QString socketName = QStringLiteral("wird-gap-test-%1")
                                       .arg(QUuid::createUuid().toString(QUuid::Id128));
        FakeDaemon daemon;
        QVERIFY(daemon.listen(socketName));
        QFile runtimeFile(QDir(appData).filePath(QStringLiteral("runtime.json")));
        QVERIFY(runtimeFile.open(QIODevice::WriteOnly));
        runtimeFile.write(QJsonDocument(QJsonObject{
                              {"pid", QCoreApplication::applicationPid()},
                              {"socketName", socketName},
                              {"token", "test-token"},
                              {"daemonVersion", "0.3.0"}})
                              .toJson(QJsonDocument::Compact));
        runtimeFile.close();

        WirdClient client;
        client.start();
        QTRY_VERIFY_WITH_TIMEOUT(client.connected(), 3000);
        QTRY_COMPARE_WITH_TIMEOUT(daemon.stateRequests(), 1, 3000);
        QCOMPARE(client.progress()->currentAyah(), 1);

        daemon.sendRevisionGap();
        QTRY_COMPARE_WITH_TIMEOUT(client.progress()->currentAyah(), 3, 3000);
        QTRY_COMPARE_WITH_TIMEOUT(daemon.stateRequests(), 2, 3000);

        daemon.failNextAyah();
        QCOMPARE(client.quran()->ayahText(1, 5), QStringLiteral("…"));
        QTRY_COMPARE_WITH_TIMEOUT(client.quran()->ayahError(1, 5),
                                  QStringLiteral("temporary failure"), 3000);
        client.quran()->retryAyah(1, 5);
        QTRY_COMPARE_WITH_TIMEOUT(client.quran()->ayahText(1, 5),
                                  QStringLiteral("ayah"), 3000);
        QTRY_VERIFY_WITH_TIMEOUT(client.error().isEmpty(), 3000);
    }

    void connectsAndKeepsSynchronousCache()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString appData = dir.filePath(QStringLiteral("data"));
        QVERIFY(QDir().mkpath(appData));
        const bool hadDataDir = qEnvironmentVariableIsSet("WIRD_DATA_DIR");
        const QByteArray oldDataDir = qgetenv("WIRD_DATA_DIR");
        qputenv("WIRD_DATA_DIR", appData.toUtf8());
        DaemonProcess daemon(appData);
        QVERIFY(daemon.process()->waitForStarted());
        const QString runtimePath = QDir(appData).filePath(QStringLiteral("runtime.json"));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(runtimePath), 5000);

        WirdClient client;
        QSignalSpy connectionSpy(&client, &WirdClient::connectedChanged);
        client.start();
        QTRY_VERIFY_WITH_TIMEOUT(client.connected(), 5000);
        QVERIFY(!client.loading());
        QVERIFY(connectionSpy.count() > 0);

        QTRY_VERIFY_WITH_TIMEOUT(client.quran()->ayahText(1, 1) != QStringLiteral("…"), 3000);
        QVERIFY(!client.quran()->ayahText(1, 1).isEmpty());

        ProgressProxy *progress = client.progress();
        progress->setDailyGoal(12);
        QTRY_COMPARE_WITH_TIMEOUT(progress->dailyGoal(), 12, 3000);
        QSignalSpy nextSpy(progress, &ProgressProxy::nextAyahFinished);
        progress->nextAyah();
        QTRY_COMPARE_WITH_TIMEOUT(progress->currentAyah(), 2, 3000);
        QTRY_COMPARE_WITH_TIMEOUT(nextSpy.count(), 1, 3000);
        QVERIFY(!nextSpy.takeFirst().at(0).toBool());

        QFile runtimeFile(runtimePath);
        QVERIFY(runtimeFile.open(QIODevice::ReadOnly));
        const QJsonObject runtime = QJsonDocument::fromJson(runtimeFile.readAll()).object();
        QLocalSocket shutdownSocket;
        shutdownSocket.connectToServer(runtime.value("socketName").toString());
        QVERIFY(shutdownSocket.waitForConnected(3000));
        shutdownSocket.write(QJsonDocument(QJsonObject{{"id", 1}, {"type", "hello"},
                                                       {"token", runtime.value("token").toString()}})
                                 .toJson(QJsonDocument::Compact) + '\n');
        QVERIFY(readJsonLine(shutdownSocket).value("ok").toBool());
        shutdownSocket.write(QJsonDocument(QJsonObject{{"id", 2}, {"type", "shutdown"}})
                                 .toJson(QJsonDocument::Compact) + '\n');
        QVERIFY(readJsonLine(shutdownSocket).value("ok").toBool());
        QVERIFY(daemon.process()->waitForFinished(5000));

        if (hadDataDir)
            qputenv("WIRD_DATA_DIR", oldDataDir);
        else
            qunsetenv("WIRD_DATA_DIR");
    }

};

QTEST_GUILESS_MAIN(TstClient)
#include "tst_client.moc"
