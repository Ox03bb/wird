#include "notifier.h"

#include <QCoreApplication>
#include <QDebug>
#include <QProcess>
#include <QStandardPaths>
#include <QStringList>

#ifdef WIRD_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#endif

#ifdef Q_OS_MACOS
namespace {
QString appleScriptString(QString value)
{
    value.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    value.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    value.replace(QLatin1Char('\n'), QLatin1Char(' '));
    return value;
}
}
#endif

namespace {

class PlatformNotifier final : public Notifier
{
public:
    bool notify(const QString &title, const QString &body, QString *error) override
    {
#ifdef Q_OS_LINUX
#ifdef WIRD_HAVE_DBUS
        if (QDBusConnection::sessionBus().isConnected()) {
            QDBusInterface notifications(QStringLiteral("org.freedesktop.Notifications"),
                                         QStringLiteral("/org/freedesktop/Notifications"),
                                         QStringLiteral("org.freedesktop.Notifications"),
                                         QDBusConnection::sessionBus());
            const QDBusReply<uint> reply = notifications.call(
                QStringLiteral("Notify"), QStringLiteral("Wird"), 0U, QString(), title, body,
                QStringList{}, QVariantMap{}, qint32(5000));
            if (reply.isValid())
                return true;
            *error = reply.error().message();
        }
#endif
        const QString binary = QStandardPaths::findExecutable(QStringLiteral("notify-send"));
        if (!binary.isEmpty()) {
            if (QProcess::startDetached(binary, {title, body}))
                return true;
            *error = QStringLiteral("Could not start notify-send");
        } else if (error->isEmpty()) {
            *error = QStringLiteral("No desktop notification service or notify-send available");
        }
#elif defined(Q_OS_MACOS)
        if (qEnvironmentVariable("WIRD_MACOS_BUNDLE_ID").isEmpty()) {
            *error = QStringLiteral("A packaged macOS notification helper identity is required");
            return false;
        }
        const QString script = QStringLiteral("display notification \"%1\" with title \"%2\"")
                                   .arg(appleScriptString(body), appleScriptString(title));
        if (QProcess::startDetached(QStringLiteral("/usr/bin/osascript"),
                                    {QStringLiteral("-e"), script}))
            return true;
        *error = QStringLiteral("Could not start macOS notification helper");
#elif defined(Q_OS_WIN)
        const QString appUserModelId = qEnvironmentVariable("WIRD_APP_USER_MODEL_ID");
        if (appUserModelId.isEmpty()) {
            *error = QStringLiteral("A registered Windows AppUserModelID is required for toast delivery");
            return false;
        }
        const QString powershell = QStandardPaths::findExecutable(QStringLiteral("powershell.exe"));
        if (!powershell.isEmpty()) {
            const QString escapedTitle = title.toHtmlEscaped();
            const QString escapedBody = body.toHtmlEscaped();
            QString escapedAppId = appUserModelId;
            escapedAppId.replace(QLatin1Char('\''), QStringLiteral("''"));
            const QString script = QStringLiteral(
                "$xml = '<toast><visual><binding template=\"ToastGeneric\"><text>%1</text>"
                "<text>%2</text></binding></visual></toast>'; "
                "$doc = New-Object Windows.Data.Xml.Dom.XmlDocument; $doc.LoadXml($xml); "
                "$toast = [Windows.UI.Notifications.ToastNotification]::new($doc); "
                "$notifier = [Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier('%3'); "
                "$notifier.Show($toast)")
                                       .arg(escapedTitle, escapedBody, escapedAppId);
            const QByteArray utf16(reinterpret_cast<const char *>(script.utf16()),
                                   script.size() * 2);
            const QByteArray encoded = utf16.toBase64();
            if (QProcess::startDetached(
                    powershell,
                    {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
                     QStringLiteral("-EncodedCommand"),
                     QString::fromLatin1(encoded)}))
                return true;
            *error = QStringLiteral("Could not start Windows toast helper");
        } else {
            *error = QStringLiteral("PowerShell is unavailable for Windows toast delivery");
        }
#else
        Q_UNUSED(title);
        Q_UNUSED(body);
        *error = QStringLiteral("No notification backend is available on this platform");
#endif
        return false;
    }
};

} // namespace

Notifier *createNotifier()
{
    return new PlatformNotifier;
}
