#include "backend_proxy.h"

#include "wird_client.h"

ProgressProxy::ProgressProxy(WirdClient *client) : QObject(client), m_client(client) {}

QVariantList ProgressProxy::accounts() const { return m_progress.value("accounts").toArray().toVariantList(); }
int ProgressProxy::activeAccount() const { return m_progress.value("activeAccount").toInt(); }
QString ProgressProxy::accountName() const { return m_progress.value("accountName").toString(); }
int ProgressProxy::accountCount() const { return m_progress.value("accountCount").toInt(); }
int ProgressProxy::dailyGoal() const { return m_goal.value("value").toInt(); }
int ProgressProxy::dailyGoalMax() const { return m_goal.value("maximum").toInt(1); }
QString ProgressProxy::dailyGoalUnit() const { return m_goal.value("unit").toString(QStringLiteral("ayah")); }
int ProgressProxy::currentSurah() const { return m_position.value("surah").toInt(1); }
int ProgressProxy::currentAyah() const { return m_position.value("ayah").toInt(1); }
QVariantList ProgressProxy::readCounts() const { return m_progress.value("readCounts").toArray().toVariantList(); }
int ProgressProxy::totalRead() const { return m_progress.value("totalRead").toInt(); }
int ProgressProxy::totalAyahs() const { return m_progress.value("totalAyahs").toInt(); }
int ProgressProxy::completedSurahs() const { return m_progress.value("completedSurahs").toInt(); }
int ProgressProxy::readToday() const { return m_progress.value("readToday").toInt(); }
int ProgressProxy::streak() const { return m_progress.value("streak").toInt(); }
int ProgressProxy::bestStreak() const { return m_progress.value("bestStreak").toInt(); }
int ProgressProxy::readingDays() const { return m_progress.value("readingDays").toInt(); }
int ProgressProxy::averagePerReadingDay() const { return m_progress.value("averagePerReadingDay").toInt(); }
QVariantList ProgressProxy::history() const { return m_progress.value("history").toArray().toVariantList(); }

int ProgressProxy::readCount(int surah) const
{
    const QJsonArray counts = m_progress.value("readCounts").toArray();
    return surah > 0 && surah <= counts.size() ? counts.at(surah - 1).toInt() : 0;
}

int ProgressProxy::firstUnreadAyah(int surah) const
{
    const int done = readCount(surah);
    const int count = m_client->quran()->ayahCount(surah);
    return done < count ? done + 1 : 1;
}

void ProgressProxy::openSurah(int surah)
{
    m_client->command(QStringLiteral("openSurah"), QJsonObject{{"surah", surah}},
                      [this](bool ok, const QJsonObject &) {
        emit openSurahFinished(ok);
    });
}

void ProgressProxy::previousAyah()
{
    m_client->command(QStringLiteral("previousAyah"), {});
}

void ProgressProxy::nextAyah()
{
    m_client->command(QStringLiteral("nextAyah"), {}, [this](bool ok, const QJsonObject &result) {
        emit nextAyahFinished(ok && result.value("finishedSurah").toBool());
    });
}

void ProgressProxy::switchAccount(int index)
{
    m_client->command(QStringLiteral("switchAccount"), QJsonObject{{"index", index}});
}

void ProgressProxy::addAccount()
{
    m_client->command(QStringLiteral("addAccount"), {});
}

void ProgressProxy::renameAccount(const QString &name)
{
    m_client->command(QStringLiteral("renameAccount"), QJsonObject{{"name", name}});
}

void ProgressProxy::removeAccount()
{
    m_client->command(QStringLiteral("removeAccount"), {});
}

void ProgressProxy::resetProgress()
{
    m_client->command(QStringLiteral("resetProgress"), {});
}

void ProgressProxy::setDailyGoal(int goal)
{
    m_client->command(QStringLiteral("setDailyGoal"), QJsonObject{{"value", goal}});
}

void ProgressProxy::setDailyGoalUnit(const QString &unit)
{
    m_client->command(QStringLiteral("setDailyGoalUnit"), QJsonObject{{"value", unit}});
}

void ProgressProxy::applyState(const QJsonObject &snapshot, const QJsonObject &details)
{
    m_position = snapshot.value("position").toObject();
    m_progress = snapshot.value("progress").toObject();
    m_goal = snapshot.value("goal").toObject();
    emit changed();
    const int completed = details.value("surahCompleted").toInt();
    if (completed > 0)
        emit surahCompleted(completed);
    if (details.value("goalReached").toBool())
        emit goalReached();
    if (details.value("khatmaCompleted").toBool())
        emit khatmaCompleted();
}

SettingsProxy::SettingsProxy(WirdClient *client) : QObject(client), m_client(client) {}

QString SettingsProxy::style() const { return m_settings.value("style").toString(QStringLiteral("brown")); }
QString SettingsProxy::mode() const { return m_settings.value("mode").toString(QStringLiteral("auto")); }
QString SettingsProxy::fontSize() const { return m_settings.value("fontSize").toString(QStringLiteral("m")); }
QString SettingsProxy::surahsView() const { return m_settings.value("surahsView").toString(QStringLiteral("list")); }
bool SettingsProxy::reminderEnabled() const { return m_settings.value("reminderEnabled").toBool(); }
int SettingsProxy::reminderHour() const { return m_settings.value("reminderHour").toInt(20); }
int SettingsProxy::reminderMinute() const { return m_settings.value("reminderMinute").toInt(); }

void SettingsProxy::applyState(const QJsonObject &snapshot)
{
    m_settings = snapshot.value("settings").toObject();
    emit changed();
}

void SettingsProxy::command(const QString &name, const QJsonValue &value)
{
    m_client->command(name, QJsonObject{{"value", value}});
}

void SettingsProxy::setStyle(const QString &value) { command(QStringLiteral("setStyle"), value); }
void SettingsProxy::setMode(const QString &value) { command(QStringLiteral("setMode"), value); }
void SettingsProxy::setFontSize(const QString &value) { command(QStringLiteral("setFontSize"), value); }
void SettingsProxy::setSurahsView(const QString &value) { command(QStringLiteral("setSurahsView"), value); }
void SettingsProxy::setReminderEnabled(bool value) { command(QStringLiteral("setReminderEnabled"), value); }
void SettingsProxy::setReminderHour(int value) { command(QStringLiteral("setReminderHour"), value); }
void SettingsProxy::setReminderMinute(int value) { command(QStringLiteral("setReminderMinute"), value); }

QuranProxy::QuranProxy(WirdClient *client) : QObject(client), m_client(client) {}

QVariantList QuranProxy::surahs() const { return m_surahs.toVariantList(); }
int QuranProxy::totalAyahs() const { return m_totalAyahs; }

void QuranProxy::applyState(const QJsonObject &snapshot)
{
    const QJsonObject metadata = snapshot.value("metadata").toObject();
    const QJsonArray surahs = metadata.value("surahs").toArray();
    const int totalAyahs = metadata.value("totalAyahs").toInt();
    const QString error = metadata.value("error").toString();
    if (m_surahs == surahs && m_totalAyahs == totalAyahs && m_error == error)
        return;
    m_surahs = surahs;
    m_totalAyahs = totalAyahs;
    m_error = error;
    ++m_metadataRevision;
    emit metadataChanged();
}

int QuranProxy::ayahCount(int surah) const
{
    return surah > 0 && surah <= m_surahs.size()
        ? m_surahs.at(surah - 1).toObject().value("ayahCount").toInt() : 0;
}

QString QuranProxy::surahName(int surah) const
{
    return surah > 0 && surah <= m_surahs.size()
        ? m_surahs.at(surah - 1).toObject().value("name").toString() : QString();
}

QString QuranProxy::key(int surah, int ayah) const
{
    return QStringLiteral("%1:%2").arg(surah).arg(ayah);
}

QString QuranProxy::ayahText(int surah, int ayah)
{
    const QString cacheKey = key(surah, ayah);
    const auto it = m_ayahCache.constFind(cacheKey);
    if (it != m_ayahCache.cend())
        return it->value("text").toString();
    prefetch(surah, ayah);
    return QStringLiteral("…");
}

QString QuranProxy::ayahError(int surah, int ayah) const
{
    return m_ayahErrors.value(key(surah, ayah));
}

void QuranProxy::retryAyah(int surah, int ayah)
{
    if (m_ayahErrors.remove(key(surah, ayah)) > 0)
        emit cacheChanged();
    prefetch(surah, ayah);
}

QString QuranProxy::bismillah(int surah)
{
    const QString cacheKey = key(surah, 1);
    const auto it = m_ayahCache.constFind(cacheKey);
    if (it != m_ayahCache.cend())
        return it->value("bismillah").toString();
    prefetch(surah, 1);
    return {};
}

void QuranProxy::prefetch(int surah, int ayah)
{
    if (surah < 1 || ayah < 1 || ayah > ayahCount(surah))
        return;
    const QString cacheKey = key(surah, ayah);
    if (m_ayahCache.contains(cacheKey) || m_inFlight.contains(cacheKey))
        return;
    m_inFlight.insert(cacheKey);
    m_client->getAyah(surah, ayah);
}

void QuranProxy::resetInFlight()
{
    if (m_inFlight.isEmpty())
        return;
    m_inFlight.clear();
    emit cacheChanged();
}

void QuranProxy::cacheAyah(const QJsonObject &ayahObject)
{
    const int surah = ayahObject.value("surah").toInt();
    const int ayah = ayahObject.value("ayah").toInt();
    const QString cacheKey = key(surah, ayah);
    m_inFlight.remove(cacheKey);
    m_ayahErrors.remove(cacheKey);
    m_ayahCache.insert(cacheKey, ayahObject);
    if (m_ayahCache.size() > 512)
        m_ayahCache.erase(m_ayahCache.begin());
    ++m_cacheRevision;
    emit cacheChanged();
}

void QuranProxy::failAyah(int surah, int ayah, const QString &error)
{
    const QString cacheKey = key(surah, ayah);
    m_inFlight.remove(cacheKey);
    m_ayahErrors.insert(cacheKey, error);
    emit cacheChanged();
}
