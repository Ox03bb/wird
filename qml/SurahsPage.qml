import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    signal opened()

    property string query: ""
    readonly property var all: quran.surahs
    readonly property var filtered: {
        var needle = Format.normalize(query)
        if (needle === "")
            return all
        var out = []
        for (var i = 0; i < all.length; ++i) {
            var s = all[i]
            if (String(s.number) === needle || Format.normalize(s.name).indexOf(needle) >= 0)
                out.push(s)
        }
        return out
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 10

        // Resume card
        AbstractButton {
            id: resume
            Layout.fillWidth: true
            implicitHeight: 64
            leftPadding: 16; rightPadding: 16; topPadding: 8; bottomPadding: 8
            focusPolicy: Qt.StrongFocus
            readonly property int surah: store.currentSurah
            onClicked: { store.openSurah(surah); page.opened() }
            Accessible.name: "تابع القراءة، سورة " + quran.surahName(surah)

            background: Rectangle {
                radius: 16
                color: resume.down ? Theme.track : Theme.surface
                border.width: 1
                border.color: Theme.accent
                FocusRing { active: resume.visualFocus }
            }
            contentItem: RowLayout {
                spacing: 12
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Txt { text: "تابع القراءة"; px: 12; role: "muted" }
                    Txt {
                        text: "سورة " + quran.surahName(resume.surah) + " · الآية " + store.firstUnreadAyah(resume.surah)
                        font.family: Theme.serif; font.pixelSize: 20; font.weight: Font.Bold
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                Icon { name: "arrow-left"; size: 22; color: Theme.accent }
            }
        }

        Field {
            id: search
            Layout.fillWidth: true
            placeholderText: "ابحث عن سورة بالاسم أو الرقم"
            Accessible.name: placeholderText
            onTextChanged: page.query = text
            Keys.onEscapePressed: text = ""
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: page.filtered
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: Scroll {}

            Txt {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 32
                visible: list.count === 0
                text: "لا توجد سورة تطابق بحثك"
                role: "muted"
            }

            delegate: AbstractButton {
                id: row
                required property var modelData
                readonly property int done: store.readCounts[modelData.number - 1] || 0
                readonly property int count: modelData.ayahCount
                width: ListView.view.width
                height: 72
                focusPolicy: Qt.StrongFocus
                onClicked: { store.openSurah(modelData.number); page.opened() }
                Accessible.name: "سورة " + modelData.name + "، التقدم " + Format.percent(done, count)

                background: Rectangle {
                    color: row.down ? Theme.track : "transparent"
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width; height: 1
                        color: Theme.line
                    }
                    FocusRing { active: row.visualFocus; anchors.margins: 2; radius: 8 }
                }
                contentItem: RowLayout {
                    spacing: 12
                    Ornament {
                        size: 40
                        label: String(row.modelData.number)
                        labelColor: Theme.text
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Txt {
                                Layout.fillWidth: true
                                text: row.modelData.name
                                font.family: Theme.serif; font.pixelSize: 19; font.weight: Font.Bold
                            }
                            Txt {
                                text: Format.percent(row.done, row.count)
                                px: 12; semi: true
                                role: row.done > 0 ? "accent" : "muted"
                            }
                        }
                        Txt {
                            text: (row.modelData.meccan ? "مكية" : "مدنية") + " · " + Format.ayatText(row.count)
                                  + (row.done === row.count ? " · مكتملة" : "")
                            px: 11; role: "muted"
                        }
                        Meter { Layout.fillWidth: true; value: row.count > 0 ? row.done / row.count : 0 }
                    }
                }
            }
        }
    }
}
