#include "quranmodel.h"

#include <QFile>
#include <QXmlStreamReader>
#include <QDebug>

QuranModel::QuranModel(QObject *parent)
    : QObject(parent)
{
    // qt_add_qml_module places this resource under the module URI by default.
    if (!load(QStringLiteral(":/qt/qml/Wird/data/quran.xml"))) {
        // Keep a development-tree fallback for running from the repository root.
        const QString firstError = m_error;
        if (!load(QStringLiteral("data/quran.xml")))
            m_error = firstError + QStringLiteral("; fallback failed: ") + m_error;
    }

    if (!m_error.isEmpty())
        qCritical().noquote() << "Wird Quran data error:" << m_error;
    else
        qInfo() << "Wird Quran loaded:" << m_surahs.size() << "surahs;"
                << [&]() { int n = 0; for (const auto &s : m_surahs) n += s.toMap().value("ayahCount").toInt(); return n; }()
                << "ayahs";

    setSelectedSuraIndex(1);
}

bool QuranModel::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = QStringLiteral("Cannot open %1: %2").arg(path, file.errorString());
        return false;
    }

    QVariantList parsedSurahs;
    QXmlStreamReader xml(&file);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QLatin1String("sura"))
            continue;

        const auto attrs = xml.attributes();
        const int suraIndex = attrs.value(QLatin1String("index")).toInt();
        const QString suraName = attrs.value(QLatin1String("name")).toString();
        QVariantList parsedAyahs;

        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("aya")) {
                const auto ayaAttrs = xml.attributes();
                QVariantMap aya;
                aya.insert(QStringLiteral("ayahIndex"), ayaAttrs.value(QLatin1String("index")).toString());
                aya.insert(QStringLiteral("ayahText"), ayaAttrs.value(QLatin1String("text")).toString());
                aya.insert(QStringLiteral("bismillah"), ayaAttrs.value(QLatin1String("bismillah")).toString());
                parsedAyahs.append(aya);
                xml.skipCurrentElement();
            } else {
                xml.skipCurrentElement();
            }
        }

        QVariantMap sura;
        sura.insert(QStringLiteral("suraIndex"), suraIndex);
        sura.insert(QStringLiteral("suraName"), suraName);
        sura.insert(QStringLiteral("ayahCount"), parsedAyahs.size());
        sura.insert(QStringLiteral("ayahs"), parsedAyahs);
        parsedSurahs.append(sura);
    }

    if (xml.hasError()) {
        m_error = QStringLiteral("XML parse error at line %1, column %2: %3")
                      .arg(xml.lineNumber()).arg(xml.columnNumber()).arg(xml.errorString());
        return false;
    }
    if (parsedSurahs.isEmpty()) {
        m_error = QStringLiteral("The XML file contains no <sura> elements.");
        return false;
    }

    m_surahs = parsedSurahs;
    m_error.clear();
    return true;
}

void QuranModel::setSelectedSuraIndex(int index)
{
    if (index < 1 || index > m_surahs.size() || index == m_selectedSuraIndex)
        return;

    m_selectedSuraIndex = index;
    m_ayahs = m_surahs.at(index - 1).toMap().value(QStringLiteral("ayahs")).toList();
    emit ayahsChanged();
}
