#pragma once

#include <QLockFile>
#include <QString>

struct RuntimeInfo
{
    qint64 pid = 0;
    QString socketName;
    QString socketPath;
    QString token;
    int protocolVersion = 0;
    QString daemonVersion;
    QString startedAt;
};

class RuntimeInfoStore final
{
public:
    enum class ProcessIdentity {
        NotRunning,
        WirdDaemon,
        DifferentProcess,
        Unknown
    };

    explicit RuntimeInfoStore(QString appDataPath);

    bool acquire(QString *error);
    bool write(const RuntimeInfo &info, QString *error) const;
    bool remove(QString *error) const;
    QString path() const { return m_runtimePath; }
    QString appDataPath() const { return m_appDataPath; }

    static bool read(const QString &path, RuntimeInfo *info, QString *error);
    static QString chooseSocketName(QString *socketPath, QString *error);
    static ProcessIdentity processIdentity(qint64 pid);

private:
    QString m_appDataPath;
    QString m_runtimePath;
    QLockFile m_lock;
};
