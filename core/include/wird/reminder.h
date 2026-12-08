#pragma once

#include <QDate>
#include <QDateTime>
#include <QObject>
#include <QTimer>

class AppSettings;
class ProgressStore;

// Fires due() once a day at the configured time, unless today's goal is
// already met. Works while the app is running (it can be minimised).
class Reminder final : public QObject
{
    Q_OBJECT
public:
    Reminder(AppSettings *settings, ProgressStore *store, QObject *parent = nullptr);

    // Public so tests can drive it with a fake clock.
    void check(const QDateTime &now);

signals:
    void due();

private:
    void rearm(const QDateTime &now);

    AppSettings *m_settings;
    ProgressStore *m_store;
    QTimer m_tick;
    QDate m_lastFired;
};
