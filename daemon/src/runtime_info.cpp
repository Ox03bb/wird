#include "runtime_info.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#ifdef Q_OS_UNIX
#include <cerrno>
#include <csignal>
#include <unistd.h>
#ifdef Q_OS_MACOS
#include <libproc.h>
#endif
#endif

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

RuntimeInfoStore::RuntimeInfoStore(QString appDataPath)
    : m_appDataPath(std::move(appDataPath)),
      m_runtimePath(QDir(m_appDataPath).filePath(QStringLiteral("runtime.json"))),
      m_lock(QDir(m_appDataPath).filePath(QStringLiteral("daemon.lock")))
{
    m_lock.setStaleLockTime(0);
}

bool RuntimeInfoStore::acquire(QString *error)
{
    if (!QDir().mkpath(m_appDataPath)) {
        *error = QStringLiteral("Cannot create daemon data directory: %1").arg(m_appDataPath);
        return false;
    }
#ifdef Q_OS_UNIX
    QFile::setPermissions(m_appDataPath, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                            | QFileDevice::ExeOwner);
#endif
    QLockFile startupLock(QDir(m_appDataPath).filePath(QStringLiteral("daemon.startup.lock")));
    startupLock.setStaleLockTime(0);
    if (!startupLock.tryLock(1000)) {
        *error = QStringLiteral("Another wird-daemon is starting for this profile");
        return false;
    }
    if (m_lock.tryLock(0))
        return true;

    qint64 lockPid = 0;
    QString lockHost;
    QString lockApp;
    if (!m_lock.getLockInfo(&lockPid, &lockHost, &lockApp)) {
        *error = QStringLiteral("Cannot inspect the existing daemon lock");
        return false;
    }
    if (!lockHost.isEmpty() && lockHost != QHostInfo::localHostName()) {
        *error = QStringLiteral("Daemon lock belongs to another host");
        return false;
    }
    if (processIdentity(lockPid) != ProcessIdentity::DifferentProcess) {
        *error = QStringLiteral("Another wird-daemon instance owns the profile");
        return false;
    }

    RuntimeInfo staleInfo;
    QString runtimeError;
    if (!read(m_runtimePath, &staleInfo, &runtimeError) || staleInfo.pid != lockPid) {
        *error = QStringLiteral("Lock owner identity differs from runtime metadata; refusing cleanup");
        return false;
    }
    QLocalSocket probe;
    probe.connectToServer(staleInfo.socketName);
    if (probe.waitForConnected(150)) {
        *error = QStringLiteral("A server is still listening at %1").arg(staleInfo.socketName);
        return false;
    }
    if (!staleInfo.socketPath.isEmpty() && QFileInfo::exists(staleInfo.socketPath)
        && !QLocalServer::removeServer(staleInfo.socketName)) {
        *error = QStringLiteral("Cannot remove stale local socket: %1").arg(staleInfo.socketPath);
        return false;
    }
    if (!QFile::remove(m_runtimePath)) {
        *error = QStringLiteral("Cannot remove stale runtime metadata: %1").arg(m_runtimePath);
        return false;
    }
    if (!QFile::remove(m_lock.fileName())) {
        *error = QStringLiteral("Cannot remove stale daemon lock: %1").arg(m_lock.fileName());
        return false;
    }
    if (m_lock.tryLock(0))
        return true;
    *error = QStringLiteral("Another wird-daemon instance owns the profile");
    return false;
}

RuntimeInfoStore::ProcessIdentity RuntimeInfoStore::processIdentity(qint64 pid)
{
    if (pid <= 0)
        return ProcessIdentity::Unknown;
    QString executablePath;
#ifdef Q_OS_LINUX
    const QString processDir = QStringLiteral("/proc/%1").arg(pid);
    if (!QDir(processDir).exists())
        return ProcessIdentity::NotRunning;
    const QFileInfo executable(QDir(processDir).filePath(QStringLiteral("exe")));
    executablePath = executable.symLinkTarget();
    if (executablePath.isEmpty())
        return ProcessIdentity::Unknown;
#elif defined(Q_OS_MACOS)
    char path[PROC_PIDPATHINFO_MAXSIZE] = {};
    if (proc_pidpath(pid_t(pid), path, sizeof(path)) <= 0) {
        if (::kill(pid_t(pid), 0) == -1 && errno == ESRCH)
            return ProcessIdentity::NotRunning;
        return ProcessIdentity::Unknown;
    }
    executablePath = QString::fromLocal8Bit(path);
#elif defined(Q_OS_WIN)
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, DWORD(pid));
    if (!process) {
        return GetLastError() == ERROR_INVALID_PARAMETER
            ? ProcessIdentity::NotRunning : ProcessIdentity::Unknown;
    }
    wchar_t path[32768] = {};
    DWORD size = DWORD(sizeof(path) / sizeof(path[0]));
    const BOOL success = QueryFullProcessImageNameW(process, 0, path, &size);
    CloseHandle(process);
    if (!success)
        return ProcessIdentity::Unknown;
    executablePath = QString::fromWCharArray(path, int(size));
#else
    Q_UNUSED(pid);
    return ProcessIdentity::Unknown;
#endif
    const QString fileName = QFileInfo(executablePath).fileName();
    return fileName.compare(QStringLiteral("wird-daemon"), Qt::CaseInsensitive) == 0
            || fileName.compare(QStringLiteral("wird-daemon.exe"), Qt::CaseInsensitive) == 0
        ? ProcessIdentity::WirdDaemon : ProcessIdentity::DifferentProcess;
}

bool RuntimeInfoStore::write(const RuntimeInfo &info, QString *error) const
{
    QSaveFile file(m_runtimePath);
    if (!file.open(QIODevice::WriteOnly)) {
        *error = QStringLiteral("Cannot write runtime information: %1").arg(file.errorString());
        return false;
    }
    const QJsonObject object{{"pid", info.pid},
                             {"socketName", info.socketName},
                             {"socketPath", info.socketPath},
                             {"token", info.token},
                             {"protocolVersion", info.protocolVersion},
                             {"daemonVersion", info.daemonVersion},
                             {"startedAt", info.startedAt}};
    if (file.write(QJsonDocument(object).toJson(QJsonDocument::Compact)) < 0
        || !file.commit()) {
        *error = QStringLiteral("Cannot commit runtime information: %1").arg(file.errorString());
        return false;
    }
#ifdef Q_OS_UNIX
    QFile::setPermissions(m_runtimePath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
#endif
    return true;
}

bool RuntimeInfoStore::remove(QString *error) const
{
    if (!QFile::exists(m_runtimePath) || QFile::remove(m_runtimePath))
        return true;
    *error = QStringLiteral("Cannot remove runtime information: %1").arg(m_runtimePath);
    return false;
}

bool RuntimeInfoStore::read(const QString &path, RuntimeInfo *info, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("Invalid runtime metadata: %1").arg(parseError.errorString());
        return false;
    }
    const QJsonObject object = document.object();
    info->pid = object.value("pid").toInteger();
    info->socketName = object.value("socketName").toString();
    info->socketPath = object.value("socketPath").toString();
    info->token = object.value("token").toString();
    info->protocolVersion = object.value("protocolVersion").toInt();
    info->daemonVersion = object.value("daemonVersion").toString();
    info->startedAt = object.value("startedAt").toString();
    if (info->socketName.isEmpty() || info->token.isEmpty() || info->pid <= 0) {
        *error = QStringLiteral("Runtime metadata is missing required fields");
        return false;
    }
    return true;
}

QString RuntimeInfoStore::chooseSocketName(QString *socketPath, QString *error)
{
#ifdef Q_OS_WIN
    Q_UNUSED(error);
    *socketPath = QString();
    return QStringLiteral("wird-%1").arg(qEnvironmentVariable("USERNAME", QStringLiteral("user")));
#else
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");
#ifdef Q_OS_MACOS
    if (runtimeDir.isEmpty())
        runtimeDir = QDir::tempPath();
#endif
    if (runtimeDir.isEmpty())
        runtimeDir = QDir::tempPath();
    QString candidate = QDir(runtimeDir).filePath(QStringLiteral("wird/ipc.sock"));
    if (candidate.toLocal8Bit().size() >= 100)
        candidate = QDir(QDir::tempPath()).filePath(QStringLiteral("wird-%1/ipc.sock")
                                                           .arg(QString::number(::getuid())));
    if (candidate.toLocal8Bit().size() >= 100)
        candidate = QStringLiteral("/tmp/wird-%1.sock").arg(QString::number(::getuid()));
    if (candidate.toLocal8Bit().size() >= 100) {
        *error = QStringLiteral("Local socket path exceeds the platform limit");
        return {};
    }
    const QFileInfo socketInfo(candidate);
    if (!QDir().mkpath(socketInfo.absolutePath())) {
        *error = QStringLiteral("Cannot create local socket directory: %1")
                     .arg(socketInfo.absolutePath());
        return {};
    }
    QFile::setPermissions(socketInfo.absolutePath(), QFileDevice::ReadOwner
                                                        | QFileDevice::WriteOwner
                                                        | QFileDevice::ExeOwner);
    *socketPath = candidate;
    return candidate;
#endif
}
