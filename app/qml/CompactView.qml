import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes

// The one-row sizes. tiny (1x1): today's progress at a glance.
// Otherwise (1x2): the current ayah with previous/next.
Item {
    id: view
    property var store
    property var quran
    property bool tiny: false
    signal next()
    signal previous()

    readonly property int surah: store.currentSurah
    readonly property int ayah: store.currentAyah
    readonly property int count: {
        quran.metadataRevision
        return quran.ayahCount(surah)
    }
    readonly property string surahName: {
        quran.metadataRevision
        return quran.surahName(surah)
    }
    readonly property string verse: {
        quran.cacheRevision
        var problem = quran.ayahError(surah, ayah)
        if (problem !== "")
            return "تعذّر تحميل الآية: " + problem
        return quran.error !== "" ? "تعذّر تحميل القرآن: " + quran.error : quran.ayahText(surah, ayah)
    }
    readonly property real todayRatio: store.dailyGoal > 0
                                       ? Math.min(1, store.readToday / store.dailyGoal) : 0
    readonly property real versePx: Math.round((verse.length < 70 ? 24 : verse.length < 150 ? 22 : 19)
                                               * Theme.fontScale)
    onVerseChanged: flick.contentY = 0

    component Streak: RowLayout {
        spacing: 4
        Accessible.role: Accessible.StaticText
        Accessible.name: "سلسلة القراءة " + Format.daysText(view.store.streak)
        Icon { name: "flame"; size: 16; color: Theme.orn }
        Txt { text: String(view.store.streak); px: 14; semi: true }
    }

    // ---- 1x1 ----
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        visible: view.tiny
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Txt {
                text: "وِرْد"
                font.family: Theme.kufi; font.pixelSize: 20; font.weight: Font.Bold
                role: "orn"
            }
            Item { Layout.fillWidth: true }
            Streak {}
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Accessible.role: Accessible.StaticText
            Accessible.name: "ورد اليوم " + view.store.readToday + " من " + view.store.dailyGoal

            Item {
                id: ring
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height, 112)
                height: width

                component Arc: ShapePath {
                    property real sweep: 360
                    strokeWidth: 8
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    PathAngleArc {
                        centerX: ring.width / 2; centerY: ring.height / 2
                        radiusX: ring.width / 2 - 5; radiusY: radiusX
                        startAngle: -90
                        sweepAngle: sweep
                    }
                }
                Shape {
                    anchors.fill: parent
                    layer.enabled: true
                    layer.samples: 4
                    Arc { strokeColor: Theme.track }
                    Arc {
                        strokeColor: view.todayRatio > 0 ? Theme.accent : "transparent"
                        sweep: 360 * view.todayRatio
                    }
                }
                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 0
                    Txt {
                        Layout.alignment: Qt.AlignHCenter
                        text: String(view.store.readToday)
                        px: 26; semi: true
                    }
                    Txt {
                        Layout.alignment: Qt.AlignHCenter
                        text: "من " + view.store.dailyGoal
                        px: 11; role: "muted"
                    }
                }
            }
        }

        Txt {
            Layout.fillWidth: true
            text: view.surahName + " · الآية " + view.ayah
            px: 12; role: "muted"
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
        }
    }

    // ---- 1x2 ----
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        visible: !view.tiny
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Txt {
                Layout.fillWidth: true
                text: "سورة " + view.surahName + " · الآية " + view.ayah + " من " + view.count
                px: 12; semi: true; role: "muted"
                elide: Text.ElideRight
            }
            Streak {}
        }

        Flickable {
            id: flick
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentWidth: width
            contentHeight: Math.max(height, verseText.implicitHeight)
            ScrollBar.vertical: Scroll {}

            Txt {
                id: verseText
                width: flick.width - 8
                x: 4
                y: (flick.contentHeight - implicitHeight) / 2
                text: view.verse
                font.family: Theme.quran
                font.pixelSize: view.versePx
                lineHeightMode: Text.FixedHeight
                lineHeight: view.versePx * 1.75
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
            }
        }

        Meter { Layout.fillWidth: true; value: view.todayRatio }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            ActionButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 40
                text: "السابقة"
                iconName: "arrow-right"
                enabled: view.ayah > 1
                onClicked: view.previous()
            }
            ActionButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 40
                primary: true
                text: view.ayah === view.count ? "إتمام السورة" : "التالية"
                iconName: "arrow-left"
                onClicked: view.next()
            }
        }
    }
}
