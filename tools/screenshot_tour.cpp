// Developer tool (cmake -DWIRD_DEV_TOOLS=ON). With WIRD_SCREENSHOT_DIR set, the
// app fills the store with demo data, renders a set of screens to PNG files
// and quits. Use with QT_QPA_PLATFORM=offscreen for headless runs.
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>

#include "appsettings.h"
#include "progressstore.h"

namespace {
struct Shot { const char *name, *style, *mode, *view; int surah; };

void fillDemo(ProgressStore &store)
{
    store.setDailyGoal(10);
    const QDate end = QDate::currentDate();
    store.setDateOverride(end.addDays(-83));
    store.openSurah(1);
    for (int i = 83; i >= 0; --i) {
        store.setDateOverride(end.addDays(-i));
        int n = (i * 7) % 13;
        if (i < 12) n = qMax(n, 4);          // 12-day streak
        if (i == 0) n = 7;
        if (i == 13) n = 0;
        for (int k = 0; k < n; ++k)
            store.nextAyah();
    }
}
}

void installScreenshotTour(QQmlApplicationEngine &engine, AppSettings &settings, ProgressStore &store)
{
    const QString dir = qEnvironmentVariable("WIRD_SCREENSHOT_DIR");
    if (dir.isEmpty())
        return;
    QDir().mkpath(dir);
    fillDemo(store);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &engine,
        [&, dir](QObject *obj, const QUrl &) {
            auto *win = qobject_cast<QQuickWindow *>(obj);
            if (!win) return;
            static const Shot shots[] = {
                {"brown-light-surahs", "brown", "light", "surahs", 0},
                {"brown-light-ayah", "brown", "light", "ayah", 0},
                {"brown-light-stats", "brown", "light", "stats", 0},
                {"brown-light-settings", "brown", "light", "settings", 0},
                {"brown-dark-surahs", "brown", "dark", "surahs", 0},
                {"brown-dark-ayah", "brown", "dark", "ayah", 0},
                {"brown-dark-stats", "brown", "dark", "stats", 0},
                {"blue-light-ayah", "blue", "light", "ayah", 0},
                {"blue-dark-stats", "blue", "dark", "stats", 0},
                {"red-light-stats", "red", "light", "stats", 0},
                {"honey-dark-settings", "honey", "dark", "settings", 0},
                {"brown-light-ayah-long", "brown", "light", "ayah", 2},
            };
            auto *idx = new int(0);
            auto *step = new std::function<void()>;
            *step = [=, &settings, &store]() {
                if (*idx > 0) {
                    const Shot &prev = shots[*idx - 1];
                    win->grabWindow().save(QDir(dir).filePath(QString::fromLatin1(prev.name) + ".png"));
                }
                if (*idx >= int(sizeof(shots) / sizeof(shots[0]))) {
                    QGuiApplication::quit();
                    return;
                }
                const Shot &s = shots[*idx];
                settings.setStyle(QString::fromLatin1(s.style));
                settings.setMode(QString::fromLatin1(s.mode));
                if (s.surah) {                       // jump to a long verse: 2:282
                    store.openSurah(s.surah);
                    while (store.currentAyah() < 282) store.nextAyah();
                }
                win->setProperty("view", QString::fromLatin1(s.view));
                ++*idx;
                QTimer::singleShot(250, win, *step);
            };
            QTimer::singleShot(600, win, *step);
        });
}
