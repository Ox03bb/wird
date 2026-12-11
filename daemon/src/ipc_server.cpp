#include "ipc_server.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QTimer>

#include "protocol.h"

IpcServer::IpcServer(DaemonState *state, RuntimeInfoStore *runtimeStore,
                     RuntimeInfo info, QObject *parent)
    : QObject(parent), m_state(state), m_runtimeStore(runtimeStore), m_info(std::move(info))
{
    connect(&m_server, &QLocalServer::newConnection, this, &IpcServer::acceptConnections);
    connect(m_state, &DaemonState::stateChanged, this, &IpcServer::broadcastState);
    connect(m_state, &DaemonState::reminderDue, this, [this](const QJsonObject &payload) {
        const QJsonObject event{{"type", QString::fromLatin1(Wird::Protocol::Event)},
                                {"name", QString::fromLatin1(Wird::Protocol::ReminderDue)},
                                {"revision", m_state->revision()},
                                {"payload", payload}};
        const QByteArray line = QJsonDocument(event).toJson(QJsonDocument::Compact) + '\n';
        for (auto it = m_peers.begin(); it != m_peers.end(); ++it)
            if (it->authenticated && it.key()->state() == QLocalSocket::ConnectedState)
                it.key()->write(line);
    });
}

bool IpcServer::listen(QString *error)
{
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    const auto restrictSocket = [this, error] {
#ifdef Q_OS_UNIX
        if (!QFile::setPermissions(m_info.socketPath,
                                   QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
            *error = QStringLiteral("Cannot restrict local socket permissions");
            m_server.close();
            QLocalServer::removeServer(m_info.socketName);
            return false;
        }
#endif
        return true;
    };
    if (m_server.listen(m_info.socketName))
        return restrictSocket();

    QLocalSocket probe;
    probe.connectToServer(m_info.socketName);
    if (probe.waitForConnected(150)) {
        *error = QStringLiteral("A server is already listening at %1").arg(m_info.socketName);
        return false;
    }
    if (!QLocalServer::removeServer(m_info.socketName)) {
        *error = QStringLiteral("Cannot remove stale local socket: %1").arg(m_server.errorString());
        return false;
    }
    if (!m_server.listen(m_info.socketName)) {
        *error = QStringLiteral("Cannot listen on local socket: %1").arg(m_server.errorString());
        return false;
    }
    return restrictSocket();
}

void IpcServer::acceptConnections()
{
    while (m_server.hasPendingConnections()) {
        QLocalSocket *socket = m_server.nextPendingConnection();
        if (!socket)
            continue;
        m_peers.insert(socket, Peer{});
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] { readMessages(socket); });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket] {
            forget(socket);
            socket->deleteLater();
        });
    }
}

void IpcServer::readMessages(QLocalSocket *socket)
{
    auto peer = m_peers.find(socket);
    if (peer == m_peers.end())
        return;
    peer->buffer.append(socket->readAll());
    if (peer->buffer.size() > Wird::Protocol::MaxMessageBytes) {
        socket->disconnectFromServer();
        return;
    }
    while (true) {
        const qsizetype newline = peer->buffer.indexOf('\n');
        if (newline < 0)
            break;
        const QByteArray line = peer->buffer.left(newline);
        peer->buffer.remove(0, newline + 1);
        if (line.isEmpty())
            continue;
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            respond(socket, QJsonValue(), false, QJsonValue(),
                    QStringLiteral("Invalid JSON request"));
            continue;
        }
        handleMessage(socket, doc.object());
        if (!m_peers.contains(socket))
            return;
    }
}

void IpcServer::handleMessage(QLocalSocket *socket, const QJsonObject &message)
{
    auto peer = m_peers.find(socket);
    if (peer == m_peers.end())
        return;
    const QJsonValue id = message.value("id");
    if (id.isUndefined() || (!id.isString() && !id.isDouble())) {
        respond(socket, QJsonValue(), false, QJsonValue(),
                QStringLiteral("Request id must be a string or number"));
        return;
    }
    const QString type = message.value("type").toString();
    if (!peer->authenticated) {
        if (type != QLatin1String(Wird::Protocol::Hello)) {
            respond(socket, id, false, QJsonValue(),
                    QStringLiteral("hello must be the first message"));
            socket->disconnectFromServer();
            return;
        }
        if (message.value("token").toString() != m_info.token) {
            respond(socket, id, false, QJsonValue(), QStringLiteral("Authentication failed"));
            socket->disconnectFromServer();
            return;
        }
        peer->authenticated = true;
        const QJsonObject hello{{"protocolVersion", Wird::Protocol::Version},
                                {"daemonVersion", m_info.daemonVersion},
                                {"pid", m_info.pid},
                                {"execPath", QCoreApplication::applicationFilePath()}};
        respond(socket, id, true, hello);
        return;
    }

    if (type == QLatin1String(Wird::Protocol::GetState)) {
        respond(socket, id, true, m_state->snapshot());
    } else if (type == QLatin1String(Wird::Protocol::GetAyah)) {
        const QJsonObject args = message.value("args").toObject();
        const int surah = args.value("surah").toInt(-1);
        const int ayah = args.value("ayah").toInt(-1);
        if (surah < 1 || surah > 114 || ayah < 1 || ayah > m_state->quran()->ayahCount(surah)) {
            respond(socket, id, false, QJsonValue(), QStringLiteral("Invalid ayah location"));
            return;
        }
        respond(socket, id, true, m_state->ayah(surah, ayah));
    } else if (type == QLatin1String(Wird::Protocol::Command)) {
        const QString name = message.value("name").toString();
        bool changed = false;
        QJsonObject result;
        QString error;
        if (!m_state->command(name, message.value("args").toObject(), &changed, &result, &error)) {
            respond(socket, id, false, QJsonValue(), error);
            return;
        }
        if (changed)
            m_state->commitMutation(m_state->pendingDetails());
        respond(socket, id, true, result);
    } else if (type == QLatin1String(Wird::Protocol::Shutdown)) {
        respond(socket, id, true, QJsonObject{});
        m_shutdown = true;
        QTimer::singleShot(100, QCoreApplication::instance(), &QCoreApplication::quit);
    } else {
        respond(socket, id, false, QJsonValue(), QStringLiteral("Unknown message type"));
    }
}

void IpcServer::respond(QLocalSocket *socket, const QJsonValue &id, bool ok,
                        const QJsonValue &result, const QString &error)
{
    QJsonObject response{{"id", id},
                         {"ok", ok},
                         {"revision", m_state->revision()}};
    if (ok)
        response.insert(QStringLiteral("result"), result);
    else
        response.insert(QStringLiteral("error"), error);
    socket->write(QJsonDocument(response).toJson(QJsonDocument::Compact) + '\n');
    socket->flush();
}

void IpcServer::broadcastState(qint64 revision, const QJsonObject &state,
                               const QJsonObject &details)
{
    QJsonArray changes;
    const auto appendChange = [&changes](const QString &name, const QJsonObject &payload) {
        changes.append(QJsonObject{{"name", name}, {"payload", payload}});
    };
    if (details.value("positionChanged").toBool())
        appendChange(QString::fromLatin1(Wird::Protocol::PositionChanged),
                     state.value("position").toObject());
    if (details.value("progressChanged").toBool())
        appendChange(QString::fromLatin1(Wird::Protocol::ProgressChanged),
                     state.value("progress").toObject());
    if (details.value("goalChanged").toBool())
        appendChange(QString::fromLatin1(Wird::Protocol::GoalChanged),
                     state.value("goal").toObject());
    if (details.value("settingsChanged").toBool())
        appendChange(QString::fromLatin1(Wird::Protocol::SettingsChanged),
                     state.value("settings").toObject());
    const int completedSurah = details.value("surahCompleted").toInt();
    if (completedSurah > 0)
        appendChange(QString::fromLatin1(Wird::Protocol::SurahCompleted),
                     QJsonObject{{"surah", completedSurah}});
    if (details.value("goalReached").toBool())
        appendChange(QString::fromLatin1(Wird::Protocol::GoalReached), {});
    if (details.value("khatmaCompleted").toBool())
        appendChange(QString::fromLatin1(Wird::Protocol::KhatmaCompleted), {});

    const QJsonObject event{{"type", QString::fromLatin1(Wird::Protocol::Event)},
                            {"name", QString::fromLatin1(Wird::Protocol::StateChanged)},
                            {"revision", revision},
                            {"payload", QJsonObject{{"state", state},
                                                    {"details", details},
                                                    {"changes", changes}}}};
    const QByteArray line = QJsonDocument(event).toJson(QJsonDocument::Compact) + '\n';
    for (auto it = m_peers.begin(); it != m_peers.end(); ++it)
        if (it->authenticated && it.key()->state() == QLocalSocket::ConnectedState)
            it.key()->write(line);
}

void IpcServer::forget(QLocalSocket *socket)
{
    m_peers.remove(socket);
}

void IpcServer::shutdown()
{
    m_server.close();
    QLocalServer::removeServer(m_info.socketName);
    QString error;
    if (!m_runtimeStore->remove(&error))
        qWarning().noquote() << error;
    for (QLocalSocket *socket : m_peers.keys())
        socket->disconnectFromServer();
}
