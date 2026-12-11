#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "wird/appsettings.h"
#include "wird/progressstore.h"
#include "wird/quranmodel.h"
#include "wird/reminder.h"

class DaemonState final : public QObject
{
    Q_OBJECT
public:
    explicit DaemonState(const QString &appDataPath, QObject *parent = nullptr);

    qint64 revision() const { return m_revision; }
    QJsonObject pendingDetails() const { return m_pendingDetails; }
    QJsonObject snapshot() const;
    QJsonObject ayah(int surah, int ayah) const;
    bool command(const QString &name, const QJsonObject &args, bool *changed,
                 QJsonObject *result, QString *error);
    void commitMutation(const QJsonObject &details);

    QuranModel *quran() { return &m_quran; }
    Reminder *reminder() { return &m_reminder; }

signals:
    void reminderDue(const QJsonObject &payload);
    void stateChanged(qint64 revision, const QJsonObject &state, const QJsonObject &details);

private:
    QJsonObject stateObject() const;

    QuranModel m_quran;
    ProgressStore m_store;
    AppSettings m_settings;
    Reminder m_reminder;
    qint64 m_revision = 0;
    QJsonObject m_pendingDetails;
};
