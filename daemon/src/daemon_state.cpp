#include "daemon_state.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonValue>

DaemonState::DaemonState(const QString &appDataPath, QObject *parent)
    : QObject(parent),
      m_quran(),
      m_store(m_quran.ayahCounts(), QDir(appDataPath).filePath(QStringLiteral("progress.json")),
              m_quran.pageStarts(), m_quran.hizbStarts()),
      m_settings(qEnvironmentVariableIsSet("WIRD_DATA_DIR")
                     ? QDir(appDataPath).filePath(QStringLiteral("settings.ini")) : QString()),
      m_reminder(&m_settings, &m_store)
{
    connect(&m_reminder, &Reminder::due, this, [this] {
        const int remaining = qMax(0, m_store.dailyGoal() - m_store.readToday());
        emit reminderDue(QJsonObject{{"remaining", remaining},
                                     {"unit", m_store.dailyGoalUnit()},
                                     {"accountName", m_store.accountName()},
                                     {"surah", m_store.currentSurah()},
                                     {"ayah", m_store.currentAyah()}});
    });
    connect(&m_store, &ProgressStore::surahCompleted, this, [this](int surah) {
        m_pendingDetails.insert(QStringLiteral("surahCompleted"), surah);
    });
    connect(&m_store, &ProgressStore::goalReached, this, [this] {
        m_pendingDetails.insert(QStringLiteral("goalReached"), true);
    });
    connect(&m_store, &ProgressStore::khatmaCompleted, this, [this] {
        m_pendingDetails.insert(QStringLiteral("khatmaCompleted"), true);
    });
}

QJsonObject DaemonState::stateObject() const
{
    QJsonObject settings{{"style", m_settings.style()},
                         {"mode", m_settings.mode()},
                         {"fontSize", m_settings.fontSize()},
                         {"surahsView", m_settings.surahsView()},
                         {"reminderEnabled", m_settings.reminderEnabled()},
                         {"reminderHour", m_settings.reminderHour()},
                         {"reminderMinute", m_settings.reminderMinute()}};
    QJsonObject position{{"surah", m_store.currentSurah()},
                         {"ayah", m_store.currentAyah()}};
    QJsonObject progress{{"accounts", QJsonArray::fromVariantList(m_store.accounts())},
                         {"activeAccount", m_store.activeAccount()},
                         {"accountName", m_store.accountName()},
                         {"accountCount", m_store.accountCount()},
                         {"readCounts", QJsonArray::fromVariantList(m_store.readCounts())},
                         {"totalRead", m_store.totalRead()},
                         {"totalAyahs", m_store.totalAyahs()},
                         {"completedSurahs", m_store.completedSurahs()},
                         {"readToday", m_store.readToday()},
                         {"streak", m_store.streak()},
                         {"bestStreak", m_store.bestStreak()},
                         {"readingDays", m_store.readingDays()},
                         {"averagePerReadingDay", m_store.averagePerReadingDay()},
                         {"history", QJsonArray::fromVariantList(m_store.history())}};
    return QJsonObject{{"position", position},
                       {"progress", progress},
                       {"goal", QJsonObject{{"value", m_store.dailyGoal()},
                                            {"maximum", m_store.dailyGoalMax()},
                                            {"unit", m_store.dailyGoalUnit()}}},
                       {"settings", settings}};
}

QJsonObject DaemonState::snapshot() const
{
    QJsonArray surahs;
    for (const QVariant &surah : m_quran.surahs())
        surahs.append(QJsonObject::fromVariantMap(surah.toMap()));
    return QJsonObject{{"revision", m_revision},
                       {"metadata", QJsonObject{{"surahs", surahs},
                                                {"totalAyahs", m_quran.totalAyahs()},
                                                {"error", m_quran.error()}}},
                       {"position", stateObject().value("position")},
                       {"progress", stateObject().value("progress")},
                       {"goal", stateObject().value("goal")},
                       {"settings", stateObject().value("settings")}};
}

QJsonObject DaemonState::ayah(int surah, int ayahNumber) const
{
    return QJsonObject{{"surah", surah},
                       {"ayah", ayahNumber},
                       {"text", m_quran.ayahText(surah, ayahNumber)},
                       {"bismillah", m_quran.bismillah(surah)},
                       {"surahName", m_quran.surahName(surah)},
                       {"ayahCount", m_quran.ayahCount(surah)}};
}

bool DaemonState::command(const QString &name, const QJsonObject &args, bool *changed,
                          QJsonObject *result, QString *error)
{
    m_store.resetSaveStatus();
    m_pendingDetails = {};
    const QJsonObject before = stateObject();
    const auto intArg = [&args](const char *key, int *out) {
        const QJsonValue value = args.value(QLatin1String(key));
        if (!value.isDouble() || value.toDouble() != value.toInt())
            return false;
        *out = value.toInt();
        return true;
    };
    const auto stringArg = [&args](const char *key, QString *out) {
        const QJsonValue value = args.value(QLatin1String(key));
        if (!value.isString())
            return false;
        *out = value.toString();
        return true;
    };

    if (name == QLatin1String("openSurah")) {
        int surah = 0;
        if (!intArg("surah", &surah) || surah < 1 || surah > QuranModel::kSurahCount) {
            *error = QStringLiteral("Invalid surah");
            return false;
        }
        m_store.openSurah(surah);
    } else if (name == QLatin1String("nextAyah")) {
        const bool finished = m_store.nextAyah();
        result->insert(QStringLiteral("finishedSurah"), finished);
    } else if (name == QLatin1String("previousAyah")) {
        m_store.previousAyah();
    } else if (name == QLatin1String("setDailyGoal")) {
        int goal = 0;
        if (!intArg("value", &goal) || goal < 1 || goal > m_store.dailyGoalMax()) {
            *error = QStringLiteral("Goal value must be within the selected unit's range");
            return false;
        }
        m_store.setDailyGoal(goal);
    } else if (name == QLatin1String("setDailyGoalUnit")) {
        QString unit;
        if (!stringArg("value", &unit)
            || (unit != QLatin1String("ayah") && unit != QLatin1String("page")
                && unit != QLatin1String("hizb"))) {
            *error = QStringLiteral("Invalid goal unit");
            return false;
        }
        m_store.setDailyGoalUnit(unit);
    } else if (name == QLatin1String("resetProgress")) {
        m_store.resetProgress();
    } else if (name == QLatin1String("switchAccount")) {
        int index = -1;
        if (!intArg("index", &index) || index < 0 || index >= m_store.accountCount()) {
            *error = QStringLiteral("Invalid account index");
            return false;
        }
        m_store.switchAccount(index);
    } else if (name == QLatin1String("addAccount")) {
        const int index = m_store.addAccount();
        if (index < 0) {
            *error = QStringLiteral("The account limit has been reached");
            return false;
        }
        result->insert(QStringLiteral("index"), index);
    } else if (name == QLatin1String("renameAccount")) {
        QString accountName;
        if (!stringArg("name", &accountName) || accountName.simplified().isEmpty()
            || accountName.simplified().size() > 30) {
            *error = QStringLiteral("Account name must contain 1 to 30 characters");
            return false;
        }
        m_store.renameAccount(accountName);
    } else if (name == QLatin1String("removeAccount")) {
        if (m_store.accountCount() <= 1) {
            *error = QStringLiteral("At least one account must remain");
            return false;
        }
        m_store.removeAccount();
    } else if (name == QLatin1String("setStyle")) {
        QString value;
        if (!stringArg("value", &value) || !QStringList{"brown", "red", "honey", "blue"}.contains(value)) {
            *error = QStringLiteral("Invalid style");
            return false;
        }
        m_settings.setStyle(value);
    } else if (name == QLatin1String("setMode")) {
        QString value;
        if (!stringArg("value", &value) || !QStringList{"light", "dark", "auto"}.contains(value)) {
            *error = QStringLiteral("Invalid mode");
            return false;
        }
        m_settings.setMode(value);
    } else if (name == QLatin1String("setFontSize")) {
        QString value;
        if (!stringArg("value", &value) || !QStringList{"s", "m", "l"}.contains(value)) {
            *error = QStringLiteral("Invalid font size");
            return false;
        }
        m_settings.setFontSize(value);
    } else if (name == QLatin1String("setSurahsView")) {
        QString value;
        if (!stringArg("value", &value) || !QStringList{"list", "grid"}.contains(value)) {
            *error = QStringLiteral("Invalid surah view");
            return false;
        }
        m_settings.setSurahsView(value);
    } else if (name == QLatin1String("setReminderEnabled")) {
        const QJsonValue value = args.value("value");
        if (!value.isBool()) {
            *error = QStringLiteral("Invalid reminder enabled value");
            return false;
        }
        m_settings.setReminderEnabled(value.toBool());
    } else if (name == QLatin1String("setReminderHour")
               || name == QLatin1String("setReminderMinute")) {
        int value = -1;
        const int maximum = name == QLatin1String("setReminderHour") ? 23 : 59;
        if (!intArg("value", &value) || value < 0 || value > maximum) {
            *error = QStringLiteral("Invalid reminder time");
            return false;
        }
        if (name == QLatin1String("setReminderHour"))
            m_settings.setReminderHour(value);
        else
            m_settings.setReminderMinute(value);
    } else {
        *error = QStringLiteral("Unknown command");
        return false;
    }

    if (!m_store.lastSaveSucceeded()) {
        *error = QStringLiteral("Could not persist progress");
        return false;
    }

    const QJsonObject after = stateObject();
    *changed = before != after;
    if (*changed) {
        m_pendingDetails.insert(QStringLiteral("positionChanged"),
                               before.value("position") != after.value("position"));
        m_pendingDetails.insert(QStringLiteral("progressChanged"),
                               before.value("progress") != after.value("progress"));
        m_pendingDetails.insert(QStringLiteral("goalChanged"),
                               before.value("goal") != after.value("goal"));
        m_pendingDetails.insert(QStringLiteral("settingsChanged"),
                               before.value("settings") != after.value("settings"));
        const bool progressChanged =
            before.value("position") != after.value("position")
            || before.value("progress") != after.value("progress")
            || before.value("goal") != after.value("goal");
        const bool settingsChanged = before.value("settings") != after.value("settings");
        if (progressChanged && !m_store.lastSaveSucceeded()) {
            *error = QStringLiteral("Could not persist progress");
            return false;
        }
        if (settingsChanged && !m_settings.persist()) {
            m_settings.reload();
            *error = QStringLiteral("Could not persist settings");
            return false;
        }
    }
    return true;
}

void DaemonState::commitMutation(const QJsonObject &details)
{
    ++m_revision;
    const QJsonObject current = snapshot();
    emit stateChanged(m_revision, current, details);
    m_pendingDetails = {};
}
