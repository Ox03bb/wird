#pragma once

#include <QLocalSocket>
#include <QObject>
#include <QJsonObject>

class IpcClient final : public QObject
{
    Q_OBJECT
public:
    explicit IpcClient(QObject *parent = nullptr);
    ~IpcClient() override;

    void connectToServer(const QString &name);
    void disconnectFromServer();
    void send(const QJsonObject &message);
    QLocalSocket::LocalSocketState state() const { return m_socket.state(); }

signals:
    void connected();
    void disconnected();
    void messageReceived(const QJsonObject &message);
    void errorOccurred(const QString &message);

private:
    void readMessages();

    QLocalSocket m_socket;
    QByteArray m_buffer;
};
