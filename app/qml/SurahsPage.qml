import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page
    signal opened()
    property var store
    property var quran
    property var settings
    property bool showResume: true

    Connections {
        target: store
        function onOpenSurahFinished(ok) { if (ok) page.opened() }
    }

    property string query: ""
    readonly property string viewMode: settings.surahsView   // "list" | "grid", persisted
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
            visible: page.showResume
            Layout.fillWidth: true
            implicitHeight: 64
            leftPadding: 16; rightPadding: 16; topPadding: 8; bottomPadding: 8
            focusPolicy: Qt.StrongFocus
            readonly property int surah: store.currentSurah
            onClicked: store.openSurah(surah)
            Accessible.name: {
                quran.metadataRevision
                return "تابع القراءة، سورة " + quran.surahName(surah)
            }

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
                        text: {
                            quran.metadataRevision
                            return "سورة " + quran.surahName(resume.surah)
                                   + " · الآية " + store.firstUnreadAyah(resume.surah)
                        }
                        font.family: Theme.serif; font.pixelSize: 20; font.weight: Font.Bold
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                Icon { name: "arrow-left"; size: 22; color: Theme.accent }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Field {
                id: search
                Layout.fillWidth: true
                placeholderText: width < 200 ? "ابحث…" : "ابحث عن سورة بالاسم أو الرقم"
                Accessible.name: "ابحث عن سورة بالاسم أو الرقم"
                onTextChanged: page.query = text
                Keys.onEscapePressed: text = ""
            }

            // List/grid toggle, persisted in settings.surahsView
            Rectangle {
                implicitWidth: 92
                implicitHeight: 44
                radius: 12
                color: Theme.surface
                border.width: 1
                border.color: Theme.line

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 3
                    spacing: 3

                    Repeater {
                        model: [["list", "list", "عرض قائمة"], ["grid", "grid", "عرض شبكة"]]
                        delegate: AbstractButton {
                            id: modeBtn
                            required property var modelData
                            readonly property bool on: page.viewMode === modelData[0]
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            focusPolicy: Qt.StrongFocus
                            onClicked: settings.surahsView = modelData[0]
                            Accessible.name: modelData[2]
                            Accessible.checkable: true
                            Accessible.checked: on

                            background: Rectangle {
                                radius: 9
                                color: modeBtn.on ? Theme.accent : (modeBtn.down ? Theme.track : "transparent")
                                FocusRing { active: modeBtn.visualFocus; radius: 9 }
                            }
                            contentItem: Icon {
                                anchors.centerIn: parent
                                name: modeBtn.modelData[1]
                                size: 18
                                color: modeBtn.on ? Theme.accentText : Theme.text
                            }
                        }
                    }
                }
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.viewMode === "list"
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
                onClicked: store.openSurah(modelData.number)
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

        // Square tiles: fill grows bottom-up, split between the completed (accent)
        // and remaining (track) colors in proportion to the surah's progress.
        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.viewMode === "grid"
            clip: true
            model: page.filtered
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: Scroll {}

            readonly property int columns: Math.max(3, Math.floor(width / 84))
            readonly property real cell: columns > 0 ? width / columns : 84
            cellWidth: cell
            cellHeight: cell

            Txt {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 32
                visible: grid.count === 0
                text: "لا توجد سورة تطابق بحثك"
                role: "muted"
            }

            delegate: AbstractButton {
                id: tile
                required property var modelData
                readonly property int done: store.readCounts[modelData.number - 1] || 0
                readonly property int count: modelData.ayahCount
                readonly property real ratio: count > 0 ? Math.max(0, Math.min(1, done / count)) : 0
                readonly property real cornerRadius: Math.min(16, width / 2, height / 2)
                readonly property real progressInset: down ? 2 : 1
                width: GridView.view.cellWidth - 8
                height: GridView.view.cellHeight - 8
                focusPolicy: Qt.StrongFocus
                onClicked: store.openSurah(modelData.number)
                Accessible.name: "سورة " + modelData.name + "، التقدم " + Format.percent(done, count)

                background: Item {
                    Rectangle {                       // remaining portion (0% = whole tile)
                        anchors.fill: parent
                        radius: tile.cornerRadius
                        color: Theme.track
                    }
                    Item {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.leftMargin: tile.progressInset
                        anchors.rightMargin: tile.progressInset
                        anchors.bottomMargin: tile.progressInset
                        height: Math.max(0, parent.height - 2 * tile.progressInset) * tile.ratio
                        clip: true

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            height: Math.max(parent.height, 2 * Math.max(0, tile.cornerRadius - tile.progressInset))
                            radius: Math.max(0, tile.cornerRadius - tile.progressInset)
                            color: Theme.accent
                        }
                    }
                    Rectangle {                        // crisp outline, kept on top of the fill at 100%
                        anchors.fill: parent
                        radius: tile.cornerRadius
                        color: "transparent"
                        border.width: tile.progressInset
                        border.color: tile.down ? Theme.accent : Theme.line
                    }
                    FocusRing { active: tile.visualFocus; radius: tile.cornerRadius + 3 }
                }
                contentItem: Item {
                    ColumnLayout {
                        id: label
                        anchors.centerIn: parent
                        spacing: 2
                        Ornament {
                            Layout.alignment: Qt.AlignHCenter
                            size: 26
                            labelSize: 10
                            label: String(tile.modelData.number)
                            labelColor: Theme.text
                        }
                        Txt {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: Math.min(tile.width - 16, 86)
                            text: tile.modelData.name
                            font.family: Theme.serif; font.pixelSize: 13; font.weight: Font.Bold
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
