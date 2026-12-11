import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Flickable {
    id: page
    property var store
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    contentWidth: width
    contentHeight: col.implicitHeight + 16
    ScrollBar.vertical: Scroll {}

    readonly property var dayNames: ["اثنين", "ثلاثاء", "أربعاء", "خميس", "جمعة", "سبت", "أحد"]
    readonly property var hist: store.history
    readonly property int goal: store.dailyGoal
    readonly property string goalUnit: store.dailyGoalUnit
    readonly property real heatGoal: goalUnit === "page" ? goal * store.totalAyahs / 604
                                        : goalUnit === "hizb" ? goal * store.totalAyahs / 60 : goal
    readonly property real khatma: store.totalAyahs > 0 ? store.totalRead / store.totalAyahs : 0

    function level(n) {
        if (n <= 0) return 0
        var r = n / Math.max(1, heatGoal)
        return r < 0.5 ? 1 : r < 0.8 ? 2 : r < 1.2 ? 3 : 4
    }

    ColumnLayout {
        id: col
        x: 16
        width: page.width - 32
        spacing: 10

        // Streak + last 7 days
        Card {
            Layout.fillWidth: true
            implicitHeight: streakCol.implicitHeight + 28
            ColumnLayout {
                id: streakCol
                anchors.fill: parent
                anchors.margins: 14
                anchors.leftMargin: 16; anchors.rightMargin: 16
                spacing: 12
                RowLayout {
                    Layout.fillWidth: true
                    RowLayout {
                        spacing: 8
                        Txt {
                            text: String(store.streak)
                            font.family: Theme.kufi; font.pixelSize: 48; font.weight: Font.Bold
                            role: "accent"
                        }
                        Txt {
                            Layout.alignment: Qt.AlignBottom
                            Layout.bottomMargin: 8
                            text: store.streak === 0 ? "ابدأ سلسلتك اليوم" : Format.streakWord(store.streak)
                            px: 15; semi: true
                        }
                    }
                    Item { Layout.fillWidth: true }
                    Txt { text: "الأطول: " + Format.daysText(store.bestStreak); px: 12; role: "muted" }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Repeater {
                        model: page.hist.slice(-7)
                        delegate: ColumnLayout {
                            id: day
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.maximumWidth: 10000
                            spacing: 4
                            Rectangle {
                                Layout.alignment: Qt.AlignHCenter
                                width: 28; height: 28; radius: 14
                                color: day.modelData.count > 0 ? Theme.accent : Theme.track
                                border.width: day.index === 6 ? 2 : 0
                                border.color: Theme.text
                                Accessible.role: Accessible.StaticText
                                Accessible.name: page.dayNames[day.modelData.weekday - 1]
                                    + (day.modelData.count > 0 ? "، قرأت " + Format.ayatText(day.modelData.count) : "، لم تقرأ")
                                Icon {
                                    anchors.centerIn: parent
                                    visible: day.modelData.count > 0
                                    name: "check"; size: 14; strokeWidth: 3
                                    color: Theme.accentText
                                }
                            }
                            Txt {
                                Layout.alignment: Qt.AlignHCenter
                                text: page.dayNames[day.modelData.weekday - 1]
                                px: 10; role: "muted"
                            }
                        }
                    }
                }
            }
        }

        // Today's goal
        Card {
            Layout.fillWidth: true
            implicitHeight: goalCol.implicitHeight + 28
            ColumnLayout {
                id: goalCol
                anchors.fill: parent
                anchors.margins: 14
                anchors.leftMargin: 16; anchors.rightMargin: 16
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Txt { text: "وِرْد اليوم"; px: 14; semi: true }
                    Item { Layout.fillWidth: true }
                    Txt {
                        text: Format.dailyGoalText(page.goalUnit, store.readToday)
                            + " من " + Format.dailyGoalText(page.goalUnit, page.goal)
                        px: 13
                    }
                }
                Meter { Layout.fillWidth: true; barHeight: 8; value: store.readToday / page.goal }
                Txt {
                    text: store.readToday >= page.goal ? "أتممت وردك اليوم، بارك الله فيك"
                        : "بقي لك " + Format.dailyGoalText(page.goalUnit, page.goal - store.readToday)
                    px: 12; role: "muted"
                }
            }
        }

        // Khatma
        Card {
            Layout.fillWidth: true
            implicitHeight: khCol.implicitHeight + 28
            ColumnLayout {
                id: khCol
                anchors.fill: parent
                anchors.margins: 14
                anchors.leftMargin: 16; anchors.rightMargin: 16
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Txt { text: "تقدّم الختمة"; px: 14; semi: true }
                    Item { Layout.fillWidth: true }
                    Txt { text: (page.khatma * 100).toFixed(1) + "%"; px: 13 }
                }
                Meter { Layout.fillWidth: true; barHeight: 8; value: page.khatma }
                Txt { text: store.totalRead + " من " + store.totalAyahs + " آية"; px: 12; role: "muted" }
            }
        }

        // Tiles
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: [
                    { value: store.completedSurahs, label: "سور مكتملة" },
                    { value: store.readingDays, label: "أيام قراءة" },
                    { value: store.averagePerReadingDay, label: "متوسط يوم القراءة" }
                ]
                delegate: Card {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    radius: 14
                    implicitHeight: tile.implicitHeight + 20
                    ColumnLayout {
                        id: tile
                        anchors.fill: parent
                        anchors.margins: 10
                        anchors.leftMargin: 4; anchors.rightMargin: 4
                        spacing: 2
                        Txt { Layout.alignment: Qt.AlignHCenter; text: String(modelData.value); px: 22; semi: true }
                        Txt {
                            Layout.fillWidth: true
                            text: modelData.label
                            px: 11; role: "muted"
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }

        // 12-week heat map
        Card {
            Layout.fillWidth: true
            implicitHeight: heatCol.implicitHeight + 28
            ColumnLayout {
                id: heatCol
                anchors.fill: parent
                anchors.margins: 14
                anchors.leftMargin: 16; anchors.rightMargin: 16
                spacing: 10
                Txt { text: "آخر 12 أسبوعاً"; px: 14; semi: true }
                Grid {
                    Layout.alignment: Qt.AlignHCenter
                    flow: Grid.TopToBottom
                    rows: 7
                    spacing: 3
                    Accessible.role: Accessible.Graphic
                    Accessible.name: "خريطة القراءة لآخر 84 يوماً"
                    Repeater {
                        model: page.hist
                        delegate: Rectangle {
                            required property var modelData
                            width: 18; height: 14; radius: 4
                            color: Theme.heat[page.level(modelData.count)]
                        }
                    }
                }
                RowLayout {
                    Layout.alignment: Qt.AlignRight
                    spacing: 4
                    Txt { text: "أقل"; px: 11; role: "muted" }
                    Repeater {
                        model: 5
                        delegate: Rectangle {
                            required property int index
                            width: 10; height: 10; radius: 3
                            color: Theme.heat[index]
                        }
                    }
                    Txt { text: "أكثر"; px: 11; role: "muted" }
                }
            }
        }
    }
}
