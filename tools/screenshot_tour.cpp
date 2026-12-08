#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QThread>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    if (app.arguments().size() != 2) {
        qCritical("Usage: wird-screenshot-tour <output-directory>");
        return 2;
    }

    const QString outputPath = QFileInfo(app.arguments().at(1)).absoluteFilePath();
    if (!QDir().mkpath(outputPath)) {
        qCritical("Cannot create screenshot output directory");
        return 2;
    }

    QTemporaryDir profile;
    if (!profile.isValid()) {
        qCritical("Cannot create isolated screenshot profile");
        return 2;
    }
    const QString dataPath = QDir(profile.path()).filePath(QStringLiteral("data"));
    if (!QDir().mkpath(dataPath)) {
        qCritical("Cannot create isolated screenshot data directory");
        return 2;
    }

    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("WIRD_DATA_DIR"), dataPath);
    environment.insert(QStringLiteral("WIRD_SCREENSHOT_DIR"), outputPath);
    QProcess process;
    process.setProcessEnvironment(environment);
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.setProgram(QStringLiteral(WIRD_APP_PATH));
    process.start();
    if (!process.waitForStarted()) {
        qCritical("Could not start Wird for screenshot capture");
        return 1;
    }
    process.waitForFinished(-1);
    const QString runtimePath = QDir(dataPath).filePath(QStringLiteral("runtime.json"));
    for (int attempt = 0; attempt < 30 && QFile::exists(runtimePath); ++attempt)
        QThread::msleep(100);
    if (QFile::exists(runtimePath)) {
        profile.setAutoRemove(false);
        qWarning().noquote() << "Screenshot daemon did not stop; preserving isolated profile at"
                             << profile.path();
        return 1;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        qCritical("Wird screenshot capture failed");
        return 1;
    }
    qInfo().noquote() << "Screenshots saved to" << outputPath;
    return 0;
}
