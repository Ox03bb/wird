#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QLoggingCategory>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>

#include "daemon_state.h"
#include "ipc_server.h"
#include "notifier.h"
#include "runtime_info.h"
#include "protocol.h"
#include "data_paths.h"

#ifdef Q_OS_UNIX
#include <signal.h>

namespace {
volatile sig_atomic_t shutdownRequested = 0;

void handleSignal(int signalNumber)
{
    Q_UNUSED(signalNumber);
    shutdownRequested = 1;
}
}
#endif

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("wird"));
    QCoreApplication::setOrganizationName(QStringLiteral("Wird"));
    QCoreApplication::setApplicationVersion(QStringLiteral(WIRD_VERSION));

    const QString dataPath = qEnvironmentVariable(
        "WIRD_DATA_DIR", Wird::appDataLocation());
    RuntimeInfoStore runtimeStore(dataPath);
    QString error;
    if (!runtimeStore.acquire(&error)) {
        qCritical().noquote() << error;
        return 2;
    }

    RuntimeInfo info;
    info.pid = QCoreApplication::applicationPid();
    info.socketName = RuntimeInfoStore::chooseSocketName(&info.socketPath, &error);
    if (info.socketName.isEmpty()) {
        qCritical().noquote() << error;
        return 3;
    }
    info.token = QUuid::createUuid().toString(QUuid::WithoutBraces);
    info.protocolVersion = Wird::Protocol::Version;
    info.daemonVersion = QStringLiteral(WIRD_VERSION);
    info.startedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);

    DaemonState state(dataPath);
    IpcServer server(&state, &runtimeStore, info);
    if (!server.listen(&error)) {
        qCritical().noquote() << error;
        return 4;
    }
    if (!runtimeStore.write(info, &error)) {
        qCritical().noquote() << error;
        server.shutdown();
        return 5;
    }

    Notifier *notifier = createNotifier();
    QObject::connect(&state, &DaemonState::reminderDue, &app,
                     [notifier](const QJsonObject &payload) {
        const QString title = QStringLiteral("وِرْد");
        const QString body = QStringLiteral("بقي لك %1 %2")
                                 .arg(payload.value("remaining").toInt())
                                 .arg(payload.value("unit").toString());
        QString error;
        if (!notifier->notify(title, body, &error))
            qWarning().noquote() << "Wird notification failed:" << error;
    });

#ifdef Q_OS_UNIX
    struct sigaction action{};
    action.sa_handler = handleSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGTERM, &action, nullptr);
    QTimer signalTimer;
    QObject::connect(&signalTimer, &QTimer::timeout, &app, [] {
        if (shutdownRequested)
            QCoreApplication::quit();
    });
    signalTimer.start(100);
#endif

    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app,
                     [notifier] { delete notifier; });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &server, &IpcServer::shutdown);
    const int result = app.exec();
    return result;
}
