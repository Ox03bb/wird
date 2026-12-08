#pragma once

#include <QLocalServer>
#include <QPointer>
#include <QSet>

#include "daemon_state.h"
#include "runtime_info.h"

class IpcServer final : public QObject
{
    Q_OBJECT
public:
    IpcServer(DaemonState *state, RuntimeInfoStore *runtimeStore, RuntimeInfo info,
              QObject *parent = nullptr);
    bool listen(QString *error);
    void shutdown();

private:
    struct Peer {
        QByteArray buffer;
        bool authenticated = false;
    };

    void acceptConnections();
    void readMessages(QLocalSocket *socket);
    void handleMessage(QLocalSocket *socket, const QJsonObject &message);
    void respond(QLocalSocket *socket, const QJsonValue &id, bool ok,
                 const QJsonValue &result, const QString &error = {});
    void broadcastState(qint64 revision, const QJsonObject &state,
                        const QJsonObject &details);
    void forget(QLocalSocket *socket);

    DaemonState *m_state;
    RuntimeInfoStore *m_runtimeStore;
    RuntimeInfo m_info;
    QLocalServer m_server;
    QHash<QLocalSocket *, Peer> m_peers;
    bool m_shutdown = false;
};
