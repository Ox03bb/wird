#include "ipc_client.h"

#include <QJsonDocument>
#include <QJsonParseError>

#include "protocol.h"

IpcClient::IpcClient(QObject *parent) : QObject(parent)
{
    connect(&m_socket, &QLocalSocket::connected, this, &IpcClient::connected);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        m_buffer.clear();
        emit disconnected();
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &IpcClient::readMessages);
    connect(&m_socket, &QLocalSocket::errorOccurred, this,
            [this](QLocalSocket::LocalSocketError) {
        emit errorOccurred(m_socket.errorString());
    });
}

IpcClient::~IpcClient()
{
    disconnect(&m_socket, nullptr, this, nullptr);
    m_socket.abort();
}

void IpcClient::connectToServer(const QString &name)
{
    if (m_socket.state() != QLocalSocket::UnconnectedState)
        m_socket.abort();
    m_buffer.clear();
    m_socket.connectToServer(name, QIODevice::ReadWrite);
}

void IpcClient::disconnectFromServer()
{
    m_socket.disconnectFromServer();
}

void IpcClient::send(const QJsonObject &message)
{
    if (m_socket.state() != QLocalSocket::ConnectedState) {
        emit errorOccurred(QStringLiteral("Daemon socket is not connected"));
        return;
    }
    m_socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    m_socket.flush();
}

void IpcClient::readMessages()
{
    m_buffer.append(m_socket.readAll());
    if (m_buffer.size() > Wird::Protocol::MaxMessageBytes) {
        emit errorOccurred(QStringLiteral("Daemon sent an oversized message"));
        m_socket.abort();
        return;
    }
    while (true) {
        const qsizetype newline = m_buffer.indexOf('\n');
        if (newline < 0)
            break;
        const QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        if (line.isEmpty())
            continue;
        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            emit errorOccurred(QStringLiteral("Daemon sent invalid JSON"));
            m_socket.abort();
            return;
        }
        emit messageReceived(document.object());
    }
}
