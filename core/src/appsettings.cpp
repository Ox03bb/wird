#include "wird/appsettings.h"

#include <QStringList>

namespace {
const QStringList kStyles{"brown", "red", "honey", "blue"};
const QStringList kModes{"light", "dark", "auto"};
const QStringList kSizes{"s", "m", "l"};
const QStringList kSurahsViews{"list", "grid"};
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent), m_store(std::make_unique<QSettings>())
{
    init();
}

AppSettings::AppSettings(const QString &iniPath, QObject *parent)
    : QObject(parent),
      m_store(iniPath.isEmpty() ? std::make_unique<QSettings>()
                                : std::make_unique<QSettings>(iniPath, QSettings::IniFormat))
{
    init();
}

void AppSettings::init()
{
    const QString style = m_store->value("appearance/style", m_style).toString();
    const QString mode = m_store->value("appearance/mode", m_mode).toString();
    const QString size = m_store->value("reading/fontSize", m_fontSize).toString();
    const QString surahsView = m_store->value("reading/surahsView", m_surahsView).toString();
    if (kStyles.contains(style)) m_style = style;
    if (kModes.contains(mode)) m_mode = mode;
    if (kSizes.contains(size)) m_fontSize = size;
    if (kSurahsViews.contains(surahsView)) m_surahsView = surahsView;
    m_reminder = m_store->value("reminder/enabled", false).toBool();
    m_hour = qBound(0, m_store->value("reminder/hour", 20).toInt(), 23);
    m_minute = qBound(0, m_store->value("reminder/minute", 0).toInt(), 59);
}

bool AppSettings::persist()
{
    m_store->sync();
    return m_store->status() == QSettings::NoError;
}

void AppSettings::reload()
{
    m_style = QStringLiteral("brown");
    m_mode = QStringLiteral("auto");
    m_fontSize = QStringLiteral("m");
    m_surahsView = QStringLiteral("list");
    m_reminder = false;
    m_hour = 20;
    m_minute = 0;
    init();
    emit styleChanged();
    emit modeChanged();
    emit fontSizeChanged();
    emit surahsViewChanged();
    emit reminderChanged();
}

void AppSettings::setStyle(const QString &v)
{
    if (!kStyles.contains(v) || v == m_style) return;
    m_style = v;
    m_store->setValue("appearance/style", v);
    emit styleChanged();
}

void AppSettings::setMode(const QString &v)
{
    if (!kModes.contains(v) || v == m_mode) return;
    m_mode = v;
    m_store->setValue("appearance/mode", v);
    emit modeChanged();
}

void AppSettings::setFontSize(const QString &v)
{
    if (!kSizes.contains(v) || v == m_fontSize) return;
    m_fontSize = v;
    m_store->setValue("reading/fontSize", v);
    emit fontSizeChanged();
}

void AppSettings::setSurahsView(const QString &v)
{
    if (!kSurahsViews.contains(v) || v == m_surahsView) return;
    m_surahsView = v;
    m_store->setValue("reading/surahsView", v);
    emit surahsViewChanged();
}

void AppSettings::setReminderEnabled(bool v)
{
    if (v == m_reminder) return;
    m_reminder = v;
    m_store->setValue("reminder/enabled", v);
    emit reminderChanged();
}

void AppSettings::setReminderHour(int v)
{
    v = qBound(0, v, 23);
    if (v == m_hour) return;
    m_hour = v;
    m_store->setValue("reminder/hour", v);
    emit reminderChanged();
}

void AppSettings::setReminderMinute(int v)
{
    v = qBound(0, v, 59);
    if (v == m_minute) return;
    m_minute = v;
    m_store->setValue("reminder/minute", v);
    emit reminderChanged();
}
