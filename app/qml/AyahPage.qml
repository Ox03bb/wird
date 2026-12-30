import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    signal back()
    signal finished()
    property var store
    property var quran
    property bool showBack: true

    readonly property int surah: store.currentSurah
    readonly property int ayah: store.currentAyah
    readonly property int count: {
        quran.metadataRevision
        return quran.ayahCount(surah)
    }
    readonly property string text: {
        quran.cacheRevision
        return quran.ayahText(surah, ayah)
    }
    readonly property string ayahError: {
        quran.cacheRevision
        return quran.ayahError(surah, ayah)
    }
    readonly property int done: store.readCounts[surah - 1] || 0
    readonly property bool last: ayah === count

    function next() { store.nextAyah() }
    function previous() { store.previousAyah() }
    // Also covers a surah picked from the list beside the reader.
    onSurahChanged: flick.contentY = 0
    onAyahChanged: flick.contentY = 0

    Connections {
        target: store
        function onNextAyahFinished(finishedSurah) { if (finishedSurah) page.finished() }
    }

    // Longer verses get smaller type so they fit comfortably.
    readonly property real baseSize: text.length < 70 ? 32 : text.length < 150 ? 28 : text.length < 300 ? 24 : 21
    readonly property real fontPx: Math.round(baseSize * Theme.fontScale)

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.bottomMargin: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            IconButton {
                iconName: "arrow-right"
                // Hidden by opacity so the title stays centred.
                opacity: page.showBack ? 1 : 0
                enabled: page.showBack
                Accessible.name: "العودة إلى قائمة السور"
                onClicked: page.back()
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Txt {
                    Layout.fillWidth: true
                    text: {
                        quran.metadataRevision
                        return "سورة " + quran.surahName(page.surah)
                    }
                    font.family: Theme.serif; font.pixelSize: 22; font.weight: Font.Bold
                    horizontalAlignment: Text.AlignHCenter
                }
                Txt {
                    Layout.fillWidth: true
                    text: "الآية " + page.ayah + " من " + page.count
                    px: 12; role: "muted"
                    horizontalAlignment: Text.AlignHCenter
                }
            }
            Txt {
                Layout.preferredWidth: 44
                text: Format.percent(page.done, page.count)
                px: 13; semi: true; role: "accent"
                horizontalAlignment: Text.AlignRight
            }
        }

        Meter { Layout.fillWidth: true; value: page.count > 0 ? page.done / page.count : 0 }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 20
            color: Theme.surface
            border.width: 1
            border.color: Theme.line

            Flickable {
                id: flick
                anchors.fill: parent
                anchors.margins: 1
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: width
                contentHeight: Math.max(height, body.implicitHeight + 32)
                ScrollBar.vertical: Scroll {}

                ColumnLayout {
                    id: body
                    x: 20
                    width: flick.width - 40
                    y: Math.max(16, (flick.contentHeight - implicitHeight) / 2)
                    spacing: 16

                    Txt {
                        Layout.fillWidth: true
                        visible: page.ayah === 1 && quran.cacheRevision >= 0
                                 && quran.bismillah(page.surah) !== ""
                        text: quran.bismillah(page.surah)
                        font.family: Theme.quran; font.pixelSize: 20
                        lineHeightMode: Text.FixedHeight
                        lineHeight: 36
                        role: "orn"
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                    Txt {
                        id: verse
                        Layout.fillWidth: true
                        text: page.ayahError !== ""
                              ? "تعذّر تحميل الآية: " + page.ayahError
                              : quran.error !== "" ? "تعذّر تحميل القرآن: " + quran.error : page.text
                        font.family: Theme.quran
                        font.pixelSize: page.fontPx
                        lineHeightMode: Text.FixedHeight
                        lineHeight: page.fontPx * 1.75
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                        Accessible.name: text
                    }
                    ActionButton {
                        Layout.alignment: Qt.AlignHCenter
                        visible: page.ayahError !== ""
                        text: "إعادة المحاولة"
                        onClicked: quran.retryAyah(page.surah, page.ayah)
                    }
                    Ornament {
                        Layout.alignment: Qt.AlignHCenter
                        size: 52
                        label: Format.arabicDigits(page.ayah)
                        labelFamily: Theme.serif
                        labelSize: 16
                        labelColor: Theme.orn
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            ActionButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                text: "السابقة"
                iconName: "arrow-right"
                enabled: page.ayah > 1
                onClicked: page.previous()
            }
            ActionButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                primary: true
                text: page.last ? "إتمام السورة" : "التالية"
                iconName: "arrow-left"
                onClicked: page.next()
            }
        }
    }
}
