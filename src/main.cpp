#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>

#include "quranmodel.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("وِرْد"));
    QGuiApplication::setOrganizationName(QStringLiteral("Wird"));

    QuranModel quran;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("quran"), &quran);

    const QUrl url(QStringLiteral("qrc:/qt/qml/Wird/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *object, const QUrl &objectUrl) {
        if (!object && url == objectUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
