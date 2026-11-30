#pragma once

#include <QObject>
#include <QVariantList>
#include <QString>

class QuranModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList surahs READ surahs CONSTANT)
    Q_PROPERTY(QVariantList ayahs READ ayahs NOTIFY ayahsChanged)
    Q_PROPERTY(int selectedSuraIndex READ selectedSuraIndex WRITE setSelectedSuraIndex NOTIFY ayahsChanged)
    Q_PROPERTY(QString error READ error CONSTANT)

public:
    explicit QuranModel(QObject *parent = nullptr);

    QVariantList surahs() const { return m_surahs; }
    QVariantList ayahs() const { return m_ayahs; }
    int selectedSuraIndex() const { return m_selectedSuraIndex; }
    QString error() const { return m_error; }

    void setSelectedSuraIndex(int index);

signals:
    void ayahsChanged();

private:
    bool load(const QString &path);

    QVariantList m_surahs;
    QVariantList m_ayahs;
    int m_selectedSuraIndex = 0;
    QString m_error;
};
