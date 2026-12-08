#pragma once

#include <QDate>
#include <QMap>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVector>

namespace Wird {

struct StreakInfo {
    int current = 0;
    int best = 0;
};

// Current streak counts back from today (or yesterday if today has no reading
// yet - an unfinished day never breaks the streak). Best is the longest run.
StreakInfo computeStreaks(const QMap<QDate, int> &days, const QDate &today);

struct Account {
    QString name;
    QString goalUnit = QStringLiteral("ayah");
    int ayahGoal = 10;
    int pageGoal = 2;
    int hizbGoal = 1;
    int surah = 1;                 // reading position
    int ayah = 1;
    QMap<int, int> read;           // surah -> furthest ayah read
    QMap<QDate, int> days;         // date  -> ayahs newly read that day
    QMap<QDate, int> pages;        // date  -> completed pages
    QMap<QDate, int> hizbs;        // date  -> completed hizbs
};

} // namespace Wird

// Per-account reading progress with JSON persistence.
class ProgressStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)
    Q_PROPERTY(int activeAccount READ activeAccount NOTIFY accountsChanged)
    Q_PROPERTY(QString accountName READ accountName NOTIFY accountsChanged)
    Q_PROPERTY(int accountCount READ accountCount NOTIFY accountsChanged)

    Q_PROPERTY(int dailyGoal READ dailyGoal WRITE setDailyGoal NOTIFY progressChanged)
    Q_PROPERTY(int dailyGoalMax READ dailyGoalMax NOTIFY progressChanged)
    Q_PROPERTY(QString dailyGoalUnit READ dailyGoalUnit WRITE setDailyGoalUnit NOTIFY progressChanged)
    Q_PROPERTY(int currentSurah READ currentSurah NOTIFY positionChanged)
    Q_PROPERTY(int currentAyah READ currentAyah NOTIFY positionChanged)

    Q_PROPERTY(QVariantList readCounts READ readCounts NOTIFY progressChanged)
    Q_PROPERTY(int totalRead READ totalRead NOTIFY progressChanged)
    Q_PROPERTY(int totalAyahs READ totalAyahs CONSTANT)
    Q_PROPERTY(int completedSurahs READ completedSurahs NOTIFY progressChanged)
    Q_PROPERTY(int readToday READ readToday NOTIFY progressChanged)
    Q_PROPERTY(int streak READ streak NOTIFY progressChanged)
    Q_PROPERTY(int bestStreak READ bestStreak NOTIFY progressChanged)
    Q_PROPERTY(int readingDays READ readingDays NOTIFY progressChanged)
    Q_PROPERTY(int averagePerReadingDay READ averagePerReadingDay NOTIFY progressChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY progressChanged)

public:
    static constexpr int kHistoryDays = 84;   // 12 weeks
    static constexpr int kMaxPageGoal = 604;
    static constexpr int kMaxHizbGoal = 60;
    static constexpr int kMaxAccounts = 12;

    // ayahCounts: one entry per surah. Empty filePath = in-memory only.
    explicit ProgressStore(const QVector<int> &ayahCounts, const QString &filePath = {},
                           QObject *parent = nullptr);
    ProgressStore(const QVector<int> &ayahCounts, const QString &filePath,
                  const QVector<int> &pageStarts, const QVector<int> &hizbStarts,
                  QObject *parent = nullptr);

    QVariantList accounts() const;
    int activeAccount() const { return m_active; }
    QString accountName() const { return active().name; }
    int accountCount() const { return int(m_accounts.size()); }

    int dailyGoal() const;
    int dailyGoalMax() const;
    void setDailyGoal(int goal);
    QString dailyGoalUnit() const { return active().goalUnit; }
    void setDailyGoalUnit(const QString &unit);
    int currentSurah() const { return active().surah; }
    int currentAyah() const { return active().ayah; }

    QVariantList readCounts() const;
    int totalRead() const;
    int totalAyahs() const { return m_totalAyahs; }
    int completedSurahs() const;
    int readToday() const;
    int streak() const;
    int bestStreak() const;
    int readingDays() const;
    int averagePerReadingDay() const;
    // Oldest -> newest, kHistoryDays entries: {count, weekday (1=Mon..7=Sun)}.
    QVariantList history() const;

    Q_INVOKABLE int readCount(int surah) const;
    Q_INVOKABLE int firstUnreadAyah(int surah) const;
    Q_INVOKABLE void openSurah(int surah);
    Q_INVOKABLE void previousAyah();
    // Marks the current ayah as read and advances. Returns true if this
    // finished the surah (position then moves to the next surah).
    Q_INVOKABLE bool nextAyah();

    Q_INVOKABLE void switchAccount(int index);
    Q_INVOKABLE int addAccount();
    Q_INVOKABLE void renameAccount(const QString &name);
    Q_INVOKABLE bool removeAccount();          // active one; keeps at least one
    Q_INVOKABLE void resetProgress();          // active one

    // For tests/tools: pretend it is this date (invalid date = real clock).
    void setDateOverride(const QDate &date);
    QDate today() const;
    bool load();
    bool save();
    bool lastSaveSucceeded() const { return m_lastSaveSucceeded; }
    void resetSaveStatus() { m_lastSaveSucceeded = true; }

signals:
    void accountsChanged();
    void positionChanged();
    void progressChanged();
    void surahCompleted(int surah);
    void khatmaCompleted();
    void goalReached();

private:
    const Wird::Account &active() const { return m_accounts.at(m_active); }
    Wird::Account &active() { return m_accounts[m_active]; }
    int ayahCount(int surah) const;
    int maxGoalForUnit(const QString &unit) const;
    int globalAyahIndex(int surah, int ayah) const;
    bool endsUnitAt(const QVector<int> &starts, int globalIndex) const;
    void changedAll();
    void scheduleMidnight();
    void ensureAccount();
    static QString defaultAccountName(int n);

    QVector<int> m_counts;
    QVector<int> m_pageStarts;
    QVector<int> m_hizbStarts;
    int m_totalAyahs = 0;
    QString m_path;
    QVector<Wird::Account> m_accounts;
    int m_active = 0;
    QDate m_dateOverride;
    QTimer m_midnight;
    bool m_lastSaveSucceeded = true;
    QVector<Wird::Account> m_committedAccounts;
    int m_committedActive = 0;
};
