#include "wird/reminder.h"

#include "wird/appsettings.h"
#include "wird/progressstore.h"

Reminder::Reminder(AppSettings *settings, ProgressStore *store, QObject *parent)
    : QObject(parent), m_settings(settings), m_store(store)
{
    rearm(QDateTime::currentDateTime());
    connect(settings, &AppSettings::reminderChanged, this,
            [this] { rearm(QDateTime::currentDateTime()); });
    m_tick.setInterval(15000);
    connect(&m_tick, &QTimer::timeout, this, [this] { check(QDateTime::currentDateTime()); });
    m_tick.start();
}

// If the time has already passed today, don't fire retroactively.
void Reminder::rearm(const QDateTime &now)
{
    const QTime t(m_settings->reminderHour(), m_settings->reminderMinute());
    m_lastFired = now.time() >= t ? now.date() : QDate();
}

void Reminder::check(const QDateTime &now)
{
    if (!m_settings->reminderEnabled() || m_lastFired == now.date())
        return;
    if (now.time() < QTime(m_settings->reminderHour(), m_settings->reminderMinute()))
        return;
    m_lastFired = now.date();
    if (m_store->readToday() < m_store->dailyGoal())
        emit due();
}
