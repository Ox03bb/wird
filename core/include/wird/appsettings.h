#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <memory>

// Device-level preferences (appearance, reading, reminder), persisted with QSettings.
class AppSettings final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString style READ style WRITE setStyle NOTIFY styleChanged)           // brown|red|honey|blue
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)               // light|dark|auto
    Q_PROPERTY(QString fontSize READ fontSize WRITE setFontSize NOTIFY fontSizeChanged) // s|m|l
    Q_PROPERTY(QString surahsView READ surahsView WRITE setSurahsView NOTIFY surahsViewChanged) // list|grid
    Q_PROPERTY(bool reminderEnabled READ reminderEnabled WRITE setReminderEnabled NOTIFY reminderChanged)
    Q_PROPERTY(int reminderHour READ reminderHour WRITE setReminderHour NOTIFY reminderChanged)
    Q_PROPERTY(int reminderMinute READ reminderMinute WRITE setReminderMinute NOTIFY reminderChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);               // default QSettings
    explicit AppSettings(const QString &iniPath, QObject *parent = nullptr);

    QString style() const { return m_style; }
    QString mode() const { return m_mode; }
    QString fontSize() const { return m_fontSize; }
    QString surahsView() const { return m_surahsView; }
    bool reminderEnabled() const { return m_reminder; }
    int reminderHour() const { return m_hour; }
    int reminderMinute() const { return m_minute; }
    bool persist();
    void reload();

    void setStyle(const QString &v);
    void setMode(const QString &v);
    void setFontSize(const QString &v);
    void setSurahsView(const QString &v);
    void setReminderEnabled(bool v);
    void setReminderHour(int v);
    void setReminderMinute(int v);

signals:
    void styleChanged();
    void modeChanged();
    void fontSizeChanged();
    void surahsViewChanged();
    void reminderChanged();

private:
    void init();

    std::unique_ptr<QSettings> m_store;
    QString m_style = QStringLiteral("brown");
    QString m_mode = QStringLiteral("auto");
    QString m_fontSize = QStringLiteral("m");
    QString m_surahsView = QStringLiteral("list");
    bool m_reminder = false;
    int m_hour = 20;
    int m_minute = 0;
};
