#pragma once

#include <QHash>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <functional>

#include "backend_proxy.h"
#include "ipc_client.h"

#include <QtQml/qqmlregistration.h>

class WirdClient : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(ProgressProxy *progress READ progress CONSTANT)
    Q_PROPERTY(SettingsProxy *settings READ settings CONSTANT)
    Q_PROPERTY(QuranProxy *quran READ quran CONSTANT)
    Q_PROPERTY(ReminderProxy *reminder READ reminder CONSTANT)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit WirdClient(QObject *parent = nullptr);
    ~WirdClient() override;

    ProgressProxy *progress() { return &m_progress; }
    SettingsProxy *settings() { return &m_settings; }
    QuranProxy *quran() { return &m_quran; }
    ReminderProxy *reminder() { return &m_reminder; }
    bool connected() const { return m_connected; }
    bool loading() const { return m_loading; }
    QString error() const { return m_error; }
    Q_INVOKABLE void start();
    Q_INVOKABLE void retryConnection();
    Q_INVOKABLE void shutdownDaemon();
    void command(const QString &name, const QJsonObject &args,
                 std::function<void(bool, const QJsonObject &)> callback = {});
    void getAyah(int surah, int ayah);

signals:
    void connectedChanged();
    void loadingChanged();
    void errorChanged();
    void shutdownFinished(bool ok);

private:
    using ReplyHandler = std::function<void(const QJsonObject &)>;
    void attemptConnection();
    void launchDaemon();
    QString daemonPath() const;
    QString runtimePath() const;
    void handleConnected();
    void handleMessage(const QJsonObject &message);
    void handleDisconnect();
    void scheduleRetry(int delay = -1);
    qint64 send(QJsonObject message, ReplyHandler handler = {});
    void setError(const QString &error);
    void applySnapshot(const QJsonObject &snapshot, const QJsonObject &details = {});
    void requestSnapshot();

    IpcClient m_ipc;
    ProgressProxy m_progress;
    SettingsProxy m_settings;
    QuranProxy m_quran;
    ReminderProxy m_reminder;
    QTimer m_retryTimer;
    QHash<qint64, ReplyHandler> m_handlers;
    QElapsedTimer m_spawnCooldown;
    qint64 m_nextId = 1;
    qint64 m_revision = -1;
    qint64 m_expectedDaemonPid = 0;
    int m_retryCount = 0;
    bool m_snapshotInFlight = false;
    bool m_connected = false;
    bool m_loading = true;
    bool m_started = false;
    QString m_error;
    QString m_token;
    QString m_expectedDaemonVersion;
};
