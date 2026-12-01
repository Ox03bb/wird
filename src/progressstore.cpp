#include "progressstore.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QVariantMap>

namespace Wird {

StreakInfo computeStreaks(const QMap<QDate, int> &days, const QDate &today)
{
    StreakInfo info;

    int run = 0;
    QDate prev;
    for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
        if (it.value() <= 0)
            continue;
        run = (prev.isValid() && prev.daysTo(it.key()) == 1) ? run + 1 : 1;
        info.best = qMax(info.best, run);
        prev = it.key();
    }

    QDate d = days.value(today, 0) > 0 ? today : today.addDays(-1);
    while (days.value(d, 0) > 0) {
        ++info.current;
        d = d.addDays(-1);
    }
    info.best = qMax(info.best, info.current);
    return info;
}

} // namespace Wird

using Wird::Account;

ProgressStore::ProgressStore(const QVector<int> &ayahCounts, const QString &filePath, QObject *parent)
    : QObject(parent), m_counts(ayahCounts), m_path(filePath)
{
    for (int c : std::as_const(m_counts))
        m_totalAyahs += c;

    if (!m_path.isEmpty())
        load();
    ensureAccount();

    m_midnight.setSingleShot(true);
    connect(&m_midnight, &QTimer::timeout, this, [this] {
        changedAll();
        scheduleMidnight();
    });
    scheduleMidnight();
}

QString ProgressStore::defaultAccountName(int n)
{
    return n <= 1 ? QStringLiteral("الحساب الرئيسي") : QStringLiteral("حساب %1").arg(n);
}

void ProgressStore::ensureAccount()
{
    if (m_accounts.isEmpty()) {
        Account a;
        a.name = defaultAccountName(1);
        m_accounts.append(a);
    }
    m_active = qBound(0, m_active, int(m_accounts.size()) - 1);
}

QDate ProgressStore::today() const
{
    return m_dateOverride.isValid() ? m_dateOverride : QDate::currentDate();
}

void ProgressStore::setDateOverride(const QDate &date)
{
    m_dateOverride = date;
    changedAll();
}

void ProgressStore::scheduleMidnight()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime next(now.date().addDays(1), QTime(0, 0, 1));
    m_midnight.start(int(qMin<qint64>(now.msecsTo(next), 24 * 3600 * 1000)));
}

int ProgressStore::ayahCount(int surah) const
{
    return (surah >= 1 && surah <= m_counts.size()) ? m_counts.at(surah - 1) : 0;
}

void ProgressStore::changedAll()
{
    emit accountsChanged();
    emit positionChanged();
    emit progressChanged();
}

// ---- derived values --------------------------------------------------------

QVariantList ProgressStore::accounts() const
{
    QVariantList list;
    for (const Account &a : m_accounts) {
        int total = 0;
        for (int v : a.read)
            total += v;
        QVariantMap m;
        m.insert(QStringLiteral("name"), a.name);
        m.insert(QStringLiteral("totalRead"), total);
        list.append(m);
    }
    return list;
}

QVariantList ProgressStore::readCounts() const
{
    QVariantList list;
    list.reserve(m_counts.size());
    for (int s = 1; s <= m_counts.size(); ++s)
        list.append(active().read.value(s, 0));
    return list;
}

int ProgressStore::readCount(int surah) const { return active().read.value(surah, 0); }

int ProgressStore::totalRead() const
{
    int t = 0;
    for (int v : active().read)
        t += v;
    return t;
}

int ProgressStore::completedSurahs() const
{
    int n = 0;
    for (auto it = active().read.constBegin(); it != active().read.constEnd(); ++it)
        if (it.value() > 0 && it.value() == ayahCount(it.key()))
            ++n;
    return n;
}

int ProgressStore::readToday() const { return active().days.value(today(), 0); }
int ProgressStore::streak() const { return Wird::computeStreaks(active().days, today()).current; }
int ProgressStore::bestStreak() const { return Wird::computeStreaks(active().days, today()).best; }

int ProgressStore::readingDays() const
{
    int n = 0;
    for (int v : active().days)
        if (v > 0)
            ++n;
    return n;
}

int ProgressStore::averagePerReadingDay() const
{
    int days = 0, sum = 0;
    for (int v : active().days)
        if (v > 0) {
            ++days;
            sum += v;
        }
    return days ? qRound(double(sum) / days) : 0;
}

QVariantList ProgressStore::history() const
{
    QVariantList list;
    const QDate t = today();
    for (int i = kHistoryDays - 1; i >= 0; --i) {
        const QDate d = t.addDays(-i);
        QVariantMap m;
        m.insert(QStringLiteral("count"), active().days.value(d, 0));
        m.insert(QStringLiteral("weekday"), d.dayOfWeek());
        list.append(m);
    }
    return list;
}

// ---- reading ---------------------------------------------------------------

int ProgressStore::firstUnreadAyah(int surah) const
{
    const int done = readCount(surah);
    return done < ayahCount(surah) ? done + 1 : 1;
}

void ProgressStore::openSurah(int surah)
{
    if (surah < 1 || surah > m_counts.size())
        return;
    Account &a = active();
    a.surah = surah;
    a.ayah = firstUnreadAyah(surah);
    save();
    emit positionChanged();
}

void ProgressStore::previousAyah()
{
    Account &a = active();
    if (a.ayah <= 1)
        return;
    --a.ayah;
    save();
    emit positionChanged();
}

bool ProgressStore::nextAyah()
{
    Account &a = active();
    const int count = ayahCount(a.surah);
    if (count <= 0)
        return false;

    const int ayah = qBound(1, a.ayah, count);
    const int done = a.read.value(a.surah, 0);
    const int before = readToday();
    const int totalBefore = totalRead();

    if (ayah > done) {
        a.read[a.surah] = ayah;
        a.days[today()] += ayah - done;
    }

    const bool finished = ayah == count;
    const int finishedSurah = a.surah;
    if (finished) {
        const int next = a.surah < m_counts.size() ? a.surah + 1 : a.surah;
        a.surah = next;
        a.ayah = firstUnreadAyah(next);
    } else {
        a.ayah = ayah + 1;
    }
    save();

    emit positionChanged();
    emit progressChanged();
    if (finished)
        emit surahCompleted(finishedSurah);
    if (totalRead() >= m_totalAyahs && totalBefore < m_totalAyahs)
        emit khatmaCompleted();
    if (before < a.goal && readToday() >= a.goal)
        emit goalReached();
    return finished;
}

void ProgressStore::setDailyGoal(int goal)
{
    goal = qBound(1, goal, kMaxGoal);
    if (goal == active().goal)
        return;
    active().goal = goal;
    save();
    emit progressChanged();
}

// ---- accounts --------------------------------------------------------------

void ProgressStore::switchAccount(int index)
{
    if (index < 0 || index >= m_accounts.size() || index == m_active)
        return;
    m_active = index;
    save();
    changedAll();
}

int ProgressStore::addAccount()
{
    if (m_accounts.size() >= kMaxAccounts)
        return -1;
    Account a;
    a.name = defaultAccountName(int(m_accounts.size()) + 1);
    m_accounts.append(a);
    m_active = int(m_accounts.size()) - 1;
    save();
    changedAll();
    return m_active;
}

void ProgressStore::renameAccount(const QString &name)
{
    const QString n = name.simplified().left(30);
    if (n.isEmpty() || n == active().name)
        return;
    active().name = n;
    save();
    emit accountsChanged();
}

bool ProgressStore::removeAccount()
{
    if (m_accounts.size() <= 1)
        return false;
    m_accounts.removeAt(m_active);
    m_active = qMax(0, m_active - 1);
    save();
    changedAll();
    return true;
}

void ProgressStore::resetProgress()
{
    Account &a = active();
    a.read.clear();
    a.days.clear();
    a.surah = 1;
    a.ayah = 1;
    save();
    changedAll();
}

// ---- persistence -----------------------------------------------------------

bool ProgressStore::save() const
{
    if (m_path.isEmpty())
        return true;

    QJsonArray accounts;
    for (const Account &a : m_accounts) {
        QJsonObject read, days;
        for (auto it = a.read.constBegin(); it != a.read.constEnd(); ++it)
            read.insert(QString::number(it.key()), it.value());
        for (auto it = a.days.constBegin(); it != a.days.constEnd(); ++it)
            if (it.value() > 0)
                days.insert(it.key().toString(Qt::ISODate), it.value());
        accounts.append(QJsonObject{{"name", a.name}, {"goal", a.goal}, {"surah", a.surah},
                                    {"ayah", a.ayah}, {"read", read}, {"days", days}});
    }
    const QJsonObject root{{"version", 1}, {"active", m_active}, {"accounts", accounts}};

    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile f(m_path);
    if (!f.open(QIODevice::WriteOnly)) {
        qWarning() << "Wird: cannot write progress:" << f.errorString();
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (!f.commit()) {
        qWarning() << "Wird: cannot save progress:" << f.errorString();
        return false;
    }
    return true;
}

bool ProgressStore::load()
{
    QFile f(m_path);
    if (!f.exists() || !f.open(QIODevice::ReadOnly))
        return false;

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        const QString bak = m_path + QStringLiteral(".corrupt-")
                            + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddhhmmss"));
        QFile::rename(m_path, bak);
        qWarning() << "Wird: progress file unreadable, moved to" << bak;
        return false;
    }

    const QJsonObject root = doc.object();
    QVector<Account> accounts;
    const QJsonArray arr = root.value("accounts").toArray();
    for (const QJsonValue &v : arr) {
        if (accounts.size() >= kMaxAccounts)
            break;
        const QJsonObject o = v.toObject();
        Account a;
        a.name = o.value("name").toString().simplified().left(30);
        if (a.name.isEmpty())
            a.name = defaultAccountName(int(accounts.size()) + 1);
        a.goal = qBound(1, o.value("goal").toInt(10), kMaxGoal);

        const QJsonObject read = o.value("read").toObject();
        for (auto it = read.constBegin(); it != read.constEnd(); ++it) {
            const int s = it.key().toInt();
            const int n = qBound(0, it.value().toInt(), ayahCount(s));
            if (s >= 1 && s <= m_counts.size() && n > 0)
                a.read.insert(s, n);
        }
        const QJsonObject days = o.value("days").toObject();
        for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
            const QDate d = QDate::fromString(it.key(), Qt::ISODate);
            const int n = it.value().toInt();
            if (d.isValid() && n > 0 && n < 100000)
                a.days.insert(d, n);
        }
        a.surah = qBound(1, o.value("surah").toInt(1), qMax(1, int(m_counts.size())));
        a.ayah = qBound(1, o.value("ayah").toInt(1), qMax(1, ayahCount(a.surah)));
        accounts.append(a);
    }
    if (accounts.isEmpty())
        return false;

    m_accounts = accounts;
    m_active = qBound(0, root.value("active").toInt(0), int(m_accounts.size()) - 1);
    return true;
}
