#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QQuickStyle>
#include <QScreen>
#include <QTimer>

#include <functional>
#include <iterator>
#include <memory>

#include "wird_client.h"

#ifdef WIRD_ENABLE_DEV_TOOLS
namespace {
struct Screenshot {
    const char *name;
    const char *style;
    const char *mode;
    const char *view;
};

void startScreenshotTour(QQuickWindow *window, QObject *widget, WirdClient *client,
                         const QString &outputPath, QCoreApplication *app)
{
    static const Screenshot shots[] = {
        {"brown-light-surahs", "brown", "light", "surahs"},
        {"brown-light-ayah", "brown", "light", "ayah"},
        {"brown-light-stats", "brown", "light", "stats"},
        {"brown-light-settings", "brown", "light", "settings"},
        {"brown-dark-surahs", "brown", "dark", "surahs"},
        {"brown-dark-ayah", "brown", "dark", "ayah"},
        {"brown-dark-stats", "brown", "dark", "stats"},
        {"blue-light-ayah", "blue", "light", "ayah"},
        {"blue-dark-stats", "blue", "dark", "stats"},
        {"red-light-stats", "red", "light", "stats"},
        {"honey-dark-settings", "honey", "dark", "settings"}
    };
    auto index = std::make_shared<int>(0);
    auto successful = std::make_shared<bool>(true);
    auto captureNext = std::make_shared<std::function<void()>>();
    *captureNext = [=] {
        if (*index >= int(std::size(shots))) {
            client->shutdownDaemon();
            return;
        }
        const Screenshot &shot = shots[*index];
        client->settings()->setStyle(QString::fromLatin1(shot.style));
        client->settings()->setMode(QString::fromLatin1(shot.mode));
        widget->setProperty("view", QString::fromLatin1(shot.view));
        QTimer::singleShot(600, window, [=] {
            const QImage image = window->grabWindow();
            const QString path = QDir(outputPath)
                                     .filePath(QString::fromLatin1(shot.name) + ".png");
            if (image.isNull() || !image.save(path)) {
                qWarning().noquote() << "Could not capture screenshot:" << path;
                *successful = false;
                client->shutdownDaemon();
                return;
            }
            ++*index;
            (*captureNext)();
        });
    };

    auto remaining = std::make_shared<int>(18);
    QObject::connect(client, &WirdClient::connectedChanged, client,
                     [client, remaining] {
        if (client->connected() && *remaining == 18)
            client->progress()->nextAyah();
    });
    QObject::connect(client->progress(), &ProgressProxy::nextAyahFinished, client,
                     [client, remaining, captureNext](bool) {
        if (--*remaining > 0)
            client->progress()->nextAyah();
        else
            (*captureNext)();
    });
    QObject::connect(client, &WirdClient::shutdownFinished, app,
                     [app, successful](bool ok) {
        app->exit(ok && *successful ? 0 : 1);
    });
    QTimer::singleShot(60000, app, [client, app, successful] {
        qWarning("Screenshot tour timed out");
        *successful = false;
        if (client->connected())
            client->shutdownDaemon();
        else
            app->exit(1);
    });
}
}
#endif

static void loadFonts()
{
    // Bundled SIL OFL fonts (see fonts/OFL-*.txt).
    const char *files[] = {"Amiri-Regular", "Amiri-Bold", "AmiriQuran-Regular",
                           "IBMPlexSansArabic-Regular", "IBMPlexSansArabic-SemiBold", "ReemKufi-Bold"};
    for (const char *f : files) {
        const QString path = QStringLiteral(":/qt/qml/Wird/fonts/%1.ttf").arg(QLatin1String(f));
        if (QFontDatabase::addApplicationFont(path) < 0)
            qWarning() << "Wird: could not load font" << path;
    }
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("wird"));
    QGuiApplication::setOrganizationName(QStringLiteral("Wird"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("وِرْد"));
    QGuiApplication::setApplicationVersion(QStringLiteral(WIRD_VERSION));
    QGuiApplication::setLayoutDirection(Qt::RightToLeft);

    // The UI is fully custom-styled, which the native styles don't allow.
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    loadFonts();

    WirdClient client;

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("wird"), &client);
    ctx->setContextProperty(QStringLiteral("quranBackend"), client.quran());
    ctx->setContextProperty(QStringLiteral("progressBackend"), client.progress());
    ctx->setContextProperty(QStringLiteral("settingsBackend"), client.settings());
    ctx->setContextProperty(QStringLiteral("reminderBackend"), client.reminder());
#ifdef Q_OS_WIN
    ctx->setContextProperty(QStringLiteral("wirdWindowsWidget"), true);
#else
    ctx->setContextProperty(QStringLiteral("wirdWindowsWidget"), false);
#endif

    engine.loadFromModule("Wird", "Main");
#ifdef Q_OS_WIN
    if (!engine.rootObjects().isEmpty()) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        if (window && window->screen()) {
            const QRect available = window->screen()->availableGeometry();
            window->setPosition(QPoint(available.right() - window->width() - 23,
                                       available.top() + 24));
        }
    }
#endif
#ifdef WIRD_ENABLE_DEV_TOOLS
    const QString screenshotDir = qEnvironmentVariable("WIRD_SCREENSHOT_DIR");
    if (!screenshotDir.isEmpty()) {
        QObject *root = engine.rootObjects().isEmpty() ? nullptr : engine.rootObjects().first();
        auto *window = qobject_cast<QQuickWindow *>(root);
        QObject *widget = root ? root->findChild<QObject *>(QStringLiteral("screenshotWidget"))
                               : nullptr;
        if (!window || !widget || !QDir().mkpath(screenshotDir))
            return 1;
        startScreenshotTour(window, widget, &client, screenshotDir, &app);
    }
#endif
    client.start();
    return app.exec();
}
