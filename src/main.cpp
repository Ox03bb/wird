#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>

#include "appsettings.h"
#include "progressstore.h"
#include "quranmodel.h"
#include "reminder.h"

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

    QString dataDir = qEnvironmentVariable("WIRD_DATA_DIR");
    if (dataDir.isEmpty())
        dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    QuranModel quran;
    ProgressStore store(quran.ayahCounts(), QDir(dataDir).filePath(QStringLiteral("progress.json")),
                        quran.pageStarts(), quran.hizbStarts());
    AppSettings settings;
    Reminder reminder(&settings, &store);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("quran"), &quran);
    ctx->setContextProperty(QStringLiteral("store"), &store);
    ctx->setContextProperty(QStringLiteral("settings"), &settings);
    ctx->setContextProperty(QStringLiteral("reminder"), &reminder);

#ifdef WIRD_DEV_TOOLS
    extern void installScreenshotTour(QQmlApplicationEngine &, AppSettings &, ProgressStore &);
    installScreenshotTour(engine, settings, store);
#endif

    engine.loadFromModule("Wird", "Main");
    return app.exec();
}
