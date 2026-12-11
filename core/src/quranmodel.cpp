#include "wird/quranmodel.h"
#include "wird/quranunits.h"

#include <QDebug>
#include <QFile>
#include <QVariantMap>
#include <QXmlStreamReader>

namespace {
// 1 = Meccan, 0 = Medinan (traditional classification, as in Tanzil metadata).
const char kMeccan[] =
    "100001100111011111111010111111110111111111111100011111010000000000"
    "111111111011111111111111111111100111111111101111";
}

QuranModel::QuranModel(QObject *parent)
    : QObject(parent)
{
    // qt_add_qml_module places resources under the module URI.
    if (!load(QStringLiteral(":/qt/qml/Wird/data/quran.xml"))) {
        const QString firstError = m_error;
        // Development-tree fallback when running from the repository root.
        if (!load(QStringLiteral("data/quran.xml")))
            m_error = firstError + QStringLiteral("; fallback failed: ") + m_error;
    }
    if (!m_error.isEmpty())
        qCritical().noquote() << "Wird Quran data error:" << m_error;
    else
        buildSummary();
}

QuranModel::QuranModel(const QString &xmlPath, QObject *parent)
    : QObject(parent)
{
    if (load(xmlPath))
        buildSummary();
    else
        qCritical().noquote() << "Wird Quran data error:" << m_error;
}

bool QuranModel::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = QStringLiteral("Cannot open %1: %2").arg(path, file.errorString());
        return false;
    }

    QVector<Surah> parsed;
    QXmlStreamReader xml(&file);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QLatin1String("sura"))
            continue;

        Surah s;
        s.name = xml.attributes().value(QLatin1String("name")).toString();
        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("aya")) {
                const auto attrs = xml.attributes();
                if (s.ayahs.isEmpty())
                    s.bismillah = attrs.value(QLatin1String("bismillah")).toString();
                s.ayahs.append(attrs.value(QLatin1String("text")).toString());
            }
            xml.skipCurrentElement();
        }
        parsed.append(s);
    }

    if (xml.hasError()) {
        m_error = QStringLiteral("XML parse error at line %1, column %2: %3")
                      .arg(xml.lineNumber()).arg(xml.columnNumber()).arg(xml.errorString());
        return false;
    }
    if (parsed.size() != kSurahCount) {
        m_error = QStringLiteral("Expected %1 surahs but found %2.").arg(kSurahCount).arg(parsed.size());
        return false;
    }
    for (int i = 0; i < parsed.size(); ++i)
        parsed[i].meccan = kMeccan[i] == '1';

    m_surahs = parsed;
    m_error.clear();
    return true;
}

void QuranModel::buildSummary()
{
    m_surahList.clear();
    m_totalAyahs = 0;
    for (int i = 0; i < m_surahs.size(); ++i) {
        const Surah &s = m_surahs.at(i);
        QVariantMap m;
        m.insert(QStringLiteral("number"), i + 1);
        m.insert(QStringLiteral("name"), s.name);
        m.insert(QStringLiteral("ayahCount"), int(s.ayahs.size()));
        m.insert(QStringLiteral("meccan"), s.meccan);
        m_surahList.append(m);
        m_totalAyahs += s.ayahs.size();
    }
}

QVector<int> QuranModel::ayahCounts() const
{
    QVector<int> counts(kSurahCount, 0);
    for (int i = 0; i < m_surahs.size() && i < kSurahCount; ++i)
        counts[i] = m_surahs.at(i).ayahs.size();
    return counts;
}

QVector<int> QuranModel::pageStarts() const
{
    QVector<int> starts;
    if (m_surahs.size() != kSurahCount || m_totalAyahs != 6236)
        return starts;
    starts.reserve(int(Wird::kPageStarts.size()));
    for (int start : Wird::kPageStarts)
        starts.append(start);
    return starts;
}

QVector<int> QuranModel::hizbStarts() const
{
    QVector<int> starts;
    if (m_surahs.size() != kSurahCount || m_totalAyahs != 6236)
        return starts;
    starts.reserve(int(Wird::kHizbStarts.size()));
    for (int start : Wird::kHizbStarts)
        starts.append(start);
    return starts;
}

int QuranModel::ayahCount(int surah) const
{
    return (surah >= 1 && surah <= m_surahs.size()) ? int(m_surahs.at(surah - 1).ayahs.size()) : 0;
}

QString QuranModel::surahName(int surah) const
{
    return (surah >= 1 && surah <= m_surahs.size()) ? m_surahs.at(surah - 1).name : QString();
}

QString QuranModel::ayahText(int surah, int ayah) const
{
    if (surah < 1 || surah > m_surahs.size())
        return {};
    const QStringList &a = m_surahs.at(surah - 1).ayahs;
    return (ayah >= 1 && ayah <= a.size()) ? a.at(ayah - 1) : QString();
}

QString QuranModel::bismillah(int surah) const
{
    return (surah >= 1 && surah <= m_surahs.size()) ? m_surahs.at(surah - 1).bismillah : QString();
}
