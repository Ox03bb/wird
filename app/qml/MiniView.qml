import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Reader of the "mini" size (280x340). Its header lives in WirdWidget.
Item {
    id: view
    property var store
    property var quran
    signal next()
    signal previous()

    readonly property int surah: store.currentSurah
    readonly property int ayah: store.currentAyah
    readonly property int count: {
        quran.metadataRevision
        return quran.ayahCount(surah)
    }
    readonly property string verse: {
        quran.cacheRevision
        var problem = quran.ayahError(surah, ayah)
        if (problem !== "")
            return "تعذّر تحميل الآية: " + problem
        return quran.error !== "" ? "تعذّر تحميل القرآن: " + quran.error : quran.ayahText(surah, ayah)
    }
    readonly property int done: store.readCounts[surah - 1] || 0
    readonly property real versePx: Math.round((verse.length < 150 ? 16 : verse.length < 300 ? 15 : 14)
                                               * Theme.fontScale)
    onVerseChanged: flick.contentY = 0

    component RoundButton: AbstractButton {
        id: button
        property string iconName: ""
        property bool primary: false
        implicitWidth: 30
        implicitHeight: 30
        focusPolicy: Qt.StrongFocus
        opacity: enabled ? 1 : 0.4
        background: Rectangle {
            radius: width / 2
            color: button.primary ? Theme.accent : (button.down ? Theme.track : Theme.bg)
            border.width: button.primary ? 0 : 1
            border.color: Theme.line
            FocusRing { active: button.visualFocus }
        }
        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                name: button.iconName
                size: 16
                color: button.primary ? Theme.accentText : Theme.text
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 15
        anchors.rightMargin: 15
        anchors.bottomMargin: 11
        spacing: 0

        Txt {
            Layout.fillWidth: true
            text: {
                quran.metadataRevision
                return "سورة " + quran.surahName(view.surah)
            }
            font.family: Theme.serif; font.pixelSize: 19; font.weight: Font.Bold
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
        }
        Txt {
            Layout.fillWidth: true
            text: "الآية " + view.ayah + " من " + view.count
            px: 11; role: "muted"
            horizontalAlignment: Text.AlignHCenter
        }
        Meter {
            Layout.fillWidth: true
            Layout.topMargin: 9
            barHeight: 3
            value: view.count > 0 ? view.done / view.count : 0
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 9
            radius: 14
            color: Theme.surface
            border.width: 1
            border.color: Theme.line

            // Ends above the buttons so long verses scroll without passing under them.
            Flickable {
                id: flick
                anchors.fill: parent
                anchors.margins: 1
                anchors.bottomMargin: 40
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: width
                contentHeight: Math.max(height, body.implicitHeight + 16)
                ScrollBar.vertical: Scroll {}

                ColumnLayout {
                    id: body
                    x: 20
                    width: flick.width - 40
                    y: (flick.contentHeight - implicitHeight) / 2
                    spacing: 8

                    Txt {
                        Layout.fillWidth: true
                        text: view.verse
                        font.family: Theme.quran
                        font.pixelSize: view.versePx
                        lineHeightMode: Text.FixedHeight
                        lineHeight: view.versePx * 1.7
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }
                    Ornament {
                        Layout.alignment: Qt.AlignHCenter
                        size: 28
                        label: Format.arabicDigits(view.ayah)
                        labelFamily: Theme.serif
                        labelSize: 11
                        labelColor: Theme.orn
                    }
                }
            }

            // Anchors are mirrored (RTL): "left" places a button on the right.
            RoundButton {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.margins: 8
                iconName: "arrow-right"
                enabled: view.ayah > 1
                Accessible.name: "الآية السابقة"
                onClicked: view.previous()
            }
            RoundButton {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 8
                primary: true
                iconName: view.ayah === view.count ? "check" : "arrow-left"
                Accessible.name: view.ayah === view.count ? "إتمام السورة" : "الآية التالية"
                onClicked: view.next()
            }
        }
    }
}
