#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QVariantList>

class WirdClient;

class ProgressProxy final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY changed)
    Q_PROPERTY(int activeAccount READ activeAccount NOTIFY changed)
    Q_PROPERTY(QString accountName READ accountName NOTIFY changed)
    Q_PROPERTY(int accountCount READ accountCount NOTIFY changed)
    Q_PROPERTY(int dailyGoal READ dailyGoal WRITE setDailyGoal NOTIFY changed)
    Q_PROPERTY(int dailyGoalMax READ dailyGoalMax NOTIFY changed)
    Q_PROPERTY(QString dailyGoalUnit READ dailyGoalUnit WRITE setDailyGoalUnit NOTIFY changed)
    Q_PROPERTY(int currentSurah READ currentSurah NOTIFY changed)
    Q_PROPERTY(int currentAyah READ currentAyah NOTIFY changed)
    Q_PROPERTY(QVariantList readCounts READ readCounts NOTIFY changed)
    Q_PROPERTY(int totalRead READ totalRead NOTIFY changed)
    Q_PROPERTY(int totalAyahs READ totalAyahs NOTIFY changed)
    Q_PROPERTY(int completedSurahs READ completedSurahs NOTIFY changed)
    Q_PROPERTY(int readToday READ readToday NOTIFY changed)
    Q_PROPERTY(int streak READ streak NOTIFY changed)
    Q_PROPERTY(int bestStreak READ bestStreak NOTIFY changed)
    Q_PROPERTY(int readingDays READ readingDays NOTIFY changed)
    Q_PROPERTY(int averagePerReadingDay READ averagePerReadingDay NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)

public:
    explicit ProgressProxy(WirdClient *client);

    QVariantList accounts() const;
    int activeAccount() const;
    QString accountName() const;
    int accountCount() const;
    int dailyGoal() const;
    int dailyGoalMax() const;
    QString dailyGoalUnit() const;
    int currentSurah() const;
    int currentAyah() const;
    QVariantList readCounts() const;
    int totalRead() const;
    int totalAyahs() const;
    int completedSurahs() const;
    int readToday() const;
    int streak() const;
    int bestStreak() const;
    int readingDays() const;
    int averagePerReadingDay() const;
    QVariantList history() const;

    Q_INVOKABLE int readCount(int surah) const;
    Q_INVOKABLE int firstUnreadAyah(int surah) const;
    Q_INVOKABLE void openSurah(int surah);
    Q_INVOKABLE void previousAyah();
    Q_INVOKABLE void nextAyah();
    Q_INVOKABLE void switchAccount(int index);
    Q_INVOKABLE void addAccount();
    Q_INVOKABLE void renameAccount(const QString &name);
    Q_INVOKABLE void removeAccount();
    Q_INVOKABLE void resetProgress();
    void setDailyGoal(int goal);
    void setDailyGoalUnit(const QString &unit);
    void applyState(const QJsonObject &snapshot, const QJsonObject &details);

signals:
    void changed();
    void surahCompleted(int surah);
    void khatmaCompleted();
    void goalReached();
    void nextAyahFinished(bool finishedSurah);
    void openSurahFinished(bool ok);

private:
    QJsonObject progress() const { return m_progress; }
    QJsonObject goal() const { return m_goal; }

    WirdClient *m_client;
    QJsonObject m_progress;
    QJsonObject m_goal;
    QJsonObject m_position;
};

class SettingsProxy final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString style READ style WRITE setStyle NOTIFY changed)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed)
    Q_PROPERTY(QString fontSize READ fontSize WRITE setFontSize NOTIFY changed)
    Q_PROPERTY(QString surahsView READ surahsView WRITE setSurahsView NOTIFY changed)
    Q_PROPERTY(bool reminderEnabled READ reminderEnabled WRITE setReminderEnabled NOTIFY changed)
    Q_PROPERTY(int reminderHour READ reminderHour WRITE setReminderHour NOTIFY changed)
    Q_PROPERTY(int reminderMinute READ reminderMinute WRITE setReminderMinute NOTIFY changed)

public:
    explicit SettingsProxy(WirdClient *client);

    QString style() const;
    QString mode() const;
    QString fontSize() const;
    QString surahsView() const;
    bool reminderEnabled() const;
    int reminderHour() const;
    int reminderMinute() const;
    void applyState(const QJsonObject &snapshot);

    void setStyle(const QString &value);
    void setMode(const QString &value);
    void setFontSize(const QString &value);
    void setSurahsView(const QString &value);
    void setReminderEnabled(bool value);
    void setReminderHour(int value);
    void setReminderMinute(int value);

signals:
    void changed();

private:
    void command(const QString &name, const QJsonValue &value);
    WirdClient *m_client;
    QJsonObject m_settings;
};

class QuranProxy final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList surahs READ surahs NOTIFY metadataChanged)
    Q_PROPERTY(int totalAyahs READ totalAyahs NOTIFY metadataChanged)
    Q_PROPERTY(int metadataRevision READ metadataRevision NOTIFY metadataChanged)
    Q_PROPERTY(int cacheRevision READ cacheRevision NOTIFY cacheChanged)
    Q_PROPERTY(QString error READ error NOTIFY metadataChanged)

public:
    explicit QuranProxy(WirdClient *client);

    QVariantList surahs() const;
    int totalAyahs() const;
    int metadataRevision() const { return m_metadataRevision; }
    int cacheRevision() const { return m_cacheRevision; }
    QString error() const { return m_error; }
    Q_INVOKABLE int ayahCount(int surah) const;
    Q_INVOKABLE QString surahName(int surah) const;
    Q_INVOKABLE QString ayahText(int surah, int ayah);
    Q_INVOKABLE QString bismillah(int surah);
    Q_INVOKABLE QString ayahError(int surah, int ayah) const;
    Q_INVOKABLE void retryAyah(int surah, int ayah);
    void applyState(const QJsonObject &snapshot);
    void cacheAyah(const QJsonObject &ayah);
    void failAyah(int surah, int ayah, const QString &error);
    void prefetch(int surah, int ayah);
    void resetInFlight();

signals:
    void metadataChanged();
    void cacheChanged();

private:
    QString key(int surah, int ayah) const;
    WirdClient *m_client;
    QJsonArray m_surahs;
    QHash<QString, QJsonObject> m_ayahCache;
    QHash<QString, QString> m_ayahErrors;
    QSet<QString> m_inFlight;
    int m_totalAyahs = 0;
    int m_metadataRevision = 0;
    int m_cacheRevision = 0;
    QString m_error;
};

class ReminderProxy final : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
signals:
    void due(const QVariantMap &payload);
};
