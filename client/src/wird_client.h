#pragma once

#include <QHash>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QObject>
#include <QProcess>
#include <QTemporaryFile>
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
    Q_PROPERTY(bool updateSupported READ updateSupported CONSTANT)
    Q_PROPERTY(bool checkingUpdates READ checkingUpdates NOTIFY updateStateChanged)
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY updateStateChanged)
    Q_PROPERTY(bool installingUpdate READ installingUpdate NOTIFY updateStateChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateStateChanged)
    Q_PROPERTY(QString updateStatus READ updateStatus NOTIFY updateStateChanged)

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
    bool updateSupported() const { return m_updateSupported; }
    bool checkingUpdates() const { return m_checkingUpdates; }
    bool updateAvailable() const { return m_updateAvailable; }
    bool installingUpdate() const { return m_installingUpdate; }
    QString latestVersion() const { return m_latestVersion; }
    QString updateStatus() const { return m_updateStatus; }
    Q_INVOKABLE void start();
    Q_INVOKABLE void retryConnection();
    Q_INVOKABLE void shutdownDaemon();
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void installUpdate();
    void command(const QString &name, const QJsonObject &args,
                 std::function<void(bool, const QJsonObject &)> callback = {});
    void getAyah(int surah, int ayah);

signals:
    void connectedChanged();
    void loadingChanged();
    void errorChanged();
    void updateStateChanged();
    void shutdownFinished(bool ok);

private:
    using ReplyHandler = std::function<void(const QJsonObject &)>;
    void checkForUpdates(bool notifyOnAvailable);
    void downloadUpdate();
    void installDownloadedUpdate();
    void finishUpdate(bool success, const QString &message);
    bool restartIntegration();
    void notifyUpdateAvailable();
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
    QNetworkAccessManager m_updateNetwork;
    QProcess m_updateProcess;
    QTemporaryFile *m_updateArchive = nullptr;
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
    bool m_updateSupported = false;
    bool m_checkingUpdates = false;
    bool m_updateAvailable = false;
    bool m_installingUpdate = false;
    bool m_installRequested = false;
    bool m_archiveWriteFailed = false;
    QString m_error;
    QString m_integration;
    QString m_installationPrefix;
    QString m_latestVersion;
    QString m_assetUrl;
    QString m_updateStatus;
    QString m_token;
    QString m_expectedDaemonVersion;
    QMetaObject::Connection m_updateShutdownConnection;
};
