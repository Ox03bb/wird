#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVector>

// Read-only Quran text (Tanzil Uthmani XML) plus per-surah metadata.
class QuranModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList surahs READ surahs CONSTANT)
    Q_PROPERTY(int totalAyahs READ totalAyahs CONSTANT)
    Q_PROPERTY(QString error READ error CONSTANT)

public:
    static constexpr int kSurahCount = 114;

    // Loads the bundled resource (falls back to data/quran.xml on disk).
    explicit QuranModel(QObject *parent = nullptr);
    // Loads an explicit file (used by tests and tools).
    explicit QuranModel(const QString &xmlPath, QObject *parent = nullptr);

    // [{number, name, ayahCount, meccan}] - lightweight, no ayah text.
    QVariantList surahs() const { return m_surahList; }
    int totalAyahs() const { return m_totalAyahs; }
    QString error() const { return m_error; }
    bool isValid() const { return m_error.isEmpty(); }
    // Always kSurahCount entries (zeros if loading failed).
    QVector<int> ayahCounts() const;
    QVector<int> pageStarts() const;
    QVector<int> hizbStarts() const;

    Q_INVOKABLE int ayahCount(int surah) const;
    Q_INVOKABLE QString surahName(int surah) const;
    Q_INVOKABLE QString ayahText(int surah, int ayah) const;
    // Empty for Al-Fatiha (it is verse 1 itself) and At-Tawbah.
    Q_INVOKABLE QString bismillah(int surah) const;

private:
    struct Surah {
        QString name;
        QString bismillah;
        QStringList ayahs;
        bool meccan = true;
    };

    bool load(const QString &path);
    void buildSummary();

    QVector<Surah> m_surahs;
    QVariantList m_surahList;
    int m_totalAyahs = 0;
    QString m_error;
};
