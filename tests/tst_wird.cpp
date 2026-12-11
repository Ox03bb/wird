#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "wird/appsettings.h"
#include "wird/progressstore.h"
#include "wird/quranmodel.h"
#include "wird/reminder.h"

using namespace Wird;

class TstWird : public QObject
{
    Q_OBJECT
    static QVector<int> counts() { QVector<int> c(114, 3); c[0] = 7; return c; }  // 7,3,3,...

private slots:
    void quranData()
    {
        QuranModel q(QStringLiteral(WIRD_SOURCE_DIR "/data/quran.xml"));
        QVERIFY2(q.isValid(), qPrintable(q.error()));
        QCOMPARE(q.totalAyahs(), 6236);
        QCOMPARE(q.surahs().size(), 114);
        QCOMPARE(q.pageStarts().size(), 604);
        QCOMPARE(q.hizbStarts().size(), 60);
        QCOMPARE(q.pageStarts().first(), 1);
        QCOMPARE(q.pageStarts().at(1), 8);
        QCOMPARE(q.hizbStarts().at(1), 82);
        ProgressStore goals(q.ayahCounts(), {}, q.pageStarts(), q.hizbStarts());
        QCOMPARE(goals.dailyGoalMax(), 6236);
        goals.setDailyGoalUnit("page");
        QCOMPARE(goals.dailyGoalMax(), 604);
        goals.setDailyGoalUnit("hizb");
        QCOMPARE(goals.dailyGoalMax(), 60);
        QCOMPARE(q.ayahCount(1), 7);
        QCOMPARE(q.ayahCount(2), 286);
        QCOMPARE(q.ayahCount(114), 6);
        QVERIFY(q.bismillah(1).isEmpty());
        QVERIFY(q.bismillah(9).isEmpty());
        QVERIFY(!q.bismillah(2).isEmpty());
        QVERIFY(!q.ayahText(2, 282).isEmpty());
        QVERIFY(q.ayahText(2, 287).isEmpty());
        int medinan = 0;
        for (const QVariant &v : q.surahs())
            if (!v.toMap().value("meccan").toBool()) ++medinan;
        QCOMPARE(medinan, 28);
    }

    void streaks()
    {
        const QDate t(2026, 12, 1);
        QMap<QDate, int> d;
        QCOMPARE(computeStreaks(d, t).current, 0);
        d[t.addDays(-1)] = 3; d[t.addDays(-2)] = 1;          // today empty: yesterday still counts
        QCOMPARE(computeStreaks(d, t).current, 2);
        d[t] = 5;
        QCOMPARE(computeStreaks(d, t).current, 3);
        d.clear();
        d[t.addDays(-3)] = 1;                                // broken: gap of a day
        QCOMPARE(computeStreaks(d, t).current, 0);
        d[t.addDays(-30)] = 1; d[t.addDays(-29)] = 1; d[t.addDays(-28)] = 2; d[t.addDays(-27)] = 1;
        QCOMPARE(computeStreaks(d, t).best, 4);
        d[t.addDays(-26)] = 0;                               // zero entries never count
        QCOMPARE(computeStreaks(d, t).best, 4);
    }

    void readingFlow()
    {
        ProgressStore s(counts());
        s.setDateOverride(QDate(2026, 12, 1));
        QCOMPARE(s.currentSurah(), 1);
        QCOMPARE(s.currentAyah(), 1);
        QSignalSpy done(&s, &ProgressStore::surahCompleted);
        QSignalSpy goal(&s, &ProgressStore::goalReached);
        s.setDailyGoal(3);

        s.nextAyah(); s.nextAyah();
        QCOMPARE(s.readToday(), 2);
        QCOMPARE(s.currentAyah(), 3);
        s.previousAyah(); s.previousAyah();                   // re-reading is not counted again
        QCOMPARE(s.currentAyah(), 1);
        s.previousAyah();                                     // clamped at 1
        QCOMPARE(s.currentAyah(), 1);
        s.nextAyah(); s.nextAyah();                           // re-read ayahs 1 and 2
        QCOMPARE(s.readToday(), 2);
        QCOMPARE(s.readCount(1), 2);
        QCOMPARE(goal.count(), 0);
        s.nextAyah();                                         // ayah 3: third new ayah -> goal
        QCOMPARE(goal.count(), 1);

        s.nextAyah(); s.nextAyah(); s.nextAyah();             // ayahs 4..6
        QVERIFY(s.nextAyah());                                // ayah 7 finishes surah 1
        QCOMPARE(done.count(), 1);
        QCOMPARE(s.completedSurahs(), 1);
        QCOMPARE(s.currentSurah(), 2);                        // moved on to next surah
        QCOMPARE(s.currentAyah(), 1);
        QCOMPARE(s.totalRead(), 7);
        QCOMPARE(s.readToday(), 7);
        QCOMPARE(s.streak(), 1);

        s.openSurah(1);                                       // finished surah restarts at 1
        QCOMPARE(s.currentAyah(), 1);
        s.openSurah(2);
        s.nextAyah();
        s.openSurah(2);
        QCOMPARE(s.currentAyah(), 2);                         // resumes after last read
    }

    void dayRolloverAndStats()
    {
        ProgressStore s(counts());
        s.setDateOverride(QDate(2026, 12, 1));
        s.nextAyah();
        s.setDateOverride(QDate(2026, 12, 2));
        QCOMPARE(s.readToday(), 0);
        QCOMPARE(s.streak(), 1);                              // yesterday keeps the streak alive
        s.nextAyah(); s.nextAyah();
        QCOMPARE(s.streak(), 2);
        QCOMPARE(s.readingDays(), 2);
        QCOMPARE(s.averagePerReadingDay(), 2);                // (1+2)/2 = 1.5 -> 2
        s.setDateOverride(QDate(2026, 12, 5));
        QCOMPARE(s.streak(), 0);
        QCOMPARE(s.bestStreak(), 2);
        const QVariantList h = s.history();
        QCOMPARE(h.size(), ProgressStore::kHistoryDays);
        QCOMPARE(h.last().toMap().value("count").toInt(), 0);
        QCOMPARE(h.at(h.size() - 4).toMap().value("count").toInt(), 2);   // Dec 2
    }

    void accounts()
    {
        ProgressStore s(counts());
        s.nextAyah();
        QCOMPARE(s.accountCount(), 1);
        QVERIFY(!s.removeAccount());                          // never delete the last one
        QCOMPARE(s.addAccount(), 1);
        QCOMPARE(s.totalRead(), 0);                           // independent progress
        s.renameAccount(QStringLiteral("  ضيف  "));
        QCOMPARE(s.accountName(), QStringLiteral("ضيف"));
        s.switchAccount(0);
        QCOMPARE(s.totalRead(), 1);
        s.switchAccount(1);
        QVERIFY(s.removeAccount());
        QCOMPARE(s.activeAccount(), 0);
        s.resetProgress();
        QCOMPARE(s.totalRead(), 0);
        QCOMPARE(s.streak(), 0);
        QCOMPARE(s.currentSurah(), 1);
    }

    void goalIsClamped()
    {
        ProgressStore s(counts());
        QCOMPARE(s.dailyGoalMax(), 346);
        s.setDailyGoal(0);   QCOMPARE(s.dailyGoal(), 1);
        s.setDailyGoal(999); QCOMPARE(s.dailyGoal(), 346);
    }

    void goalMaximumMatchesSelectedUnit()
    {
        ProgressStore s(counts(), {}, {1, 4, 8}, {1, 8});
        QCOMPARE(s.dailyGoalMax(), 346);
        s.setDailyGoalUnit("page");
        QCOMPARE(s.dailyGoalMax(), 3);
        s.setDailyGoal(999);
        QCOMPARE(s.dailyGoal(), 3);
        s.setDailyGoalUnit("hizb");
        QCOMPARE(s.dailyGoalMax(), 2);
        s.setDailyGoal(999);
        QCOMPARE(s.dailyGoal(), 2);
        s.setDailyGoalUnit("ayah");
        QCOMPARE(s.dailyGoalMax(), 346);
        QCOMPARE(s.dailyGoal(), 10);
    }

    void dailyGoalUnitsCountCompletedBoundaries()
    {
        ProgressStore s(counts(), {}, {1, 4, 8}, {1, 8});
        s.setDateOverride(QDate(2026, 12, 1));
        QSignalSpy goal(&s, &ProgressStore::goalReached);

        s.setDailyGoalUnit("page");
        s.setDailyGoal(1);
        s.nextAyah(); s.nextAyah();
        QCOMPARE(s.readToday(), 0);
        s.nextAyah();
        QCOMPARE(s.readToday(), 1);                           // first page ends at global ayah 3
        QCOMPARE(s.dailyGoal(), 1);
        QCOMPARE(goal.count(), 1);
        QCOMPARE(s.history().last().toMap().value("count").toInt(), 3);  // history remains ayah-based

        s.setDailyGoalUnit("hizb");
        QCOMPARE(s.readToday(), 0);
        s.nextAyah(); s.nextAyah(); s.nextAyah(); s.nextAyah();
        QCOMPARE(s.readToday(), 1);                           // first hizb ends at global ayah 7
        QCOMPARE(goal.count(), 2);

        s.setDailyGoalUnit("ayah");
        QCOMPARE(s.readToday(), 7);
        s.setDailyGoalUnit("page");
        QCOMPARE(s.readToday(), 2);
    }

    void persistence()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("sub/progress.json");
        {
            ProgressStore s(counts(), path, {1, 4, 8}, {1, 8});
            s.setDateOverride(QDate(2026, 12, 1));
            s.setDailyGoal(15);
            s.setDailyGoalUnit("page");
            s.setDailyGoal(1);
            s.nextAyah(); s.nextAyah(); s.nextAyah();
            s.addAccount();
            s.renameAccount(QStringLiteral("حساب خاص"));
            s.openSurah(5);
        }
        ProgressStore s(counts(), path, {1, 4, 8}, {1, 8});
        s.setDateOverride(QDate(2026, 12, 1));
        QCOMPARE(s.accountCount(), 2);
        QCOMPARE(s.activeAccount(), 1);
        QCOMPARE(s.accountName(), QStringLiteral("حساب خاص"));
        QCOMPARE(s.currentSurah(), 5);
        s.switchAccount(0);
        QCOMPARE(s.dailyGoalUnit(), QStringLiteral("page"));
        QCOMPARE(s.dailyGoal(), 1);
        QCOMPARE(s.readToday(), 1);
        s.setDailyGoalUnit("ayah");
        QCOMPARE(s.dailyGoal(), 15);
        QCOMPARE(s.totalRead(), 3);
        QCOMPARE(s.readToday(), 3);
    }

    void corruptFileIsRecovered()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("progress.json");
        QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{ not json"); f.close();
        ProgressStore s(counts(), path);
        QCOMPARE(s.accountCount(), 1);
        QCOMPARE(s.totalRead(), 0);
        QVERIFY(!QDir(dir.path()).entryList({"progress.json.corrupt-*"}).isEmpty());   // kept as backup
    }

    void invalidValuesAreSanitised()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("progress.json");
        QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"active":9,"accounts":[{"name":"","goal":-4,"surah":999,"ayah":-2,
                 "read":{"1":500,"2":-1,"zz":3,"200":4},"days":{"nope":3,"2026-01-01":-5,"2026-01-02":4}}]})");
        f.close();
        ProgressStore s(counts(), path);
        QCOMPARE(s.activeAccount(), 0);
        QCOMPARE(s.dailyGoal(), 1);
        QCOMPARE(s.currentSurah(), 114);
        QCOMPARE(s.currentAyah(), 1);
        QCOMPARE(s.readCount(1), 7);                          // clamped to surah length
        QCOMPARE(s.totalRead(), 7);
        QCOMPARE(s.readingDays(), 1);
        QVERIFY(!s.accountName().isEmpty());
    }

    void settingsPersistAndValidate()
    {
        QTemporaryDir dir;
        const QString ini = dir.filePath("s.ini");
        {
            AppSettings a(ini);
            QCOMPARE(a.style(), QStringLiteral("brown"));
            QCOMPARE(a.mode(), QStringLiteral("auto"));
            QCOMPARE(a.surahsView(), QStringLiteral("list"));
            a.setStyle("blue"); a.setMode("dark"); a.setFontSize("l"); a.setSurahsView("grid");
            a.setStyle("bogus"); a.setMode("x"); a.setFontSize("xl"); a.setSurahsView("bogus");  // rejected
            a.setReminderEnabled(true); a.setReminderHour(99); a.setReminderMinute(30);
        }
        AppSettings b(ini);
        QCOMPARE(b.style(), QStringLiteral("blue"));
        QCOMPARE(b.mode(), QStringLiteral("dark"));
        QCOMPARE(b.fontSize(), QStringLiteral("l"));
        QCOMPARE(b.surahsView(), QStringLiteral("grid"));
        QVERIFY(b.reminderEnabled());
        QCOMPARE(b.reminderHour(), 23);
        QCOMPARE(b.reminderMinute(), 30);
    }

    void reminderFiresOncePerDay()
    {
        QTemporaryDir dir;
        AppSettings a(dir.filePath("s.ini"));
        ProgressStore s(counts());
        s.setDateOverride(QDate(2026, 12, 1));
        s.setDailyGoal(5);
        a.setReminderHour(20); a.setReminderMinute(0);
        Reminder r(&a, &s);
        QSignalSpy due(&r, &Reminder::due);
        const QDate day(2026, 12, 1);

        r.check(QDateTime(day, QTime(21, 0)));                // disabled
        QCOMPARE(due.count(), 0);
        a.setReminderEnabled(true);                           // re-arms relative to the real clock
        r.check(QDateTime(day.addDays(1), QTime(19, 59)));    // too early
        QCOMPARE(due.count(), 0);
        r.check(QDateTime(day.addDays(1), QTime(20, 0)));
        QCOMPARE(due.count(), 1);
        r.check(QDateTime(day.addDays(1), QTime(20, 5)));     // already fired today
        QCOMPARE(due.count(), 1);
        for (int i = 0; i < 5; ++i) s.nextAyah();             // goal met -> stay quiet
        r.check(QDateTime(day.addDays(2), QTime(20, 1)));
        QCOMPARE(due.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TstWird)
#include "tst_wird.moc"
