import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 420
    height: 760
    minimumWidth: 340
    minimumHeight: 560
    visible: true
    title: "وِرْد"
    color: Theme.bg
    font.family: Theme.ui

    // surahs | ayah | stats | settings
    property string view: "surahs"
    property string backView: "surahs"

    function show(v) { view = v }
    function openSettings() {
        if (view === "settings") { view = backView; return }
        backView = view
        view = "settings"
    }

    Binding { target: Theme; property: "style"; value: settings.style }
    Binding { target: Theme; property: "mode"; value: settings.mode }
    Binding { target: Theme; property: "fontSize"; value: settings.fontSize }
    Binding { target: Theme; property: "systemDark"; value: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark }

    Connections {
        target: store
        function onSurahCompleted(surah) { toast.show("أتممت سورة " + quran.surahName(surah) + "، تقبّل الله منك") }
        function onGoalReached() { toast.show("أتممت وردك اليوم، بارك الله فيك") }
        function onKhatmaCompleted() { toast.show("ما شاء الله، أتممت الختمة") }
    }
    Connections {
        target: reminder
        function onDue() {
            toast.show("حان وقت وِردك، بقي لك "
                       + Format.dailyGoalText(store.dailyGoalUnit, store.dailyGoal - store.readToday))
            window.alert(0)
        }
    }

    Shortcut { sequences: ["Left"]; enabled: window.view === "ayah"; onActivated: ayahPage.next() }
    Shortcut { sequences: ["Right"]; enabled: window.view === "ayah" && store.currentAyah > 1; onActivated: ayahPage.previous() }
    Shortcut { sequences: ["Escape"]; enabled: window.view === "settings" || window.view === "ayah"
               onActivated: window.view === "settings" ? window.openSettings() : window.show("surahs") }
    Shortcut { sequences: ["Ctrl+,"]; onActivated: window.openSettings() }

    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: true
        LayoutMirroring.childrenInherit: true

        // Keep a comfortable reading width on large windows.
        Item {
            id: frame
            width: Math.min(parent.width, 560)
            height: parent.height
            anchors.horizontalCenter: parent.horizontalCenter

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                // Header: logo, streak, settings
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 20; Layout.rightMargin: 20
                    Layout.topMargin: 12
                    Txt {
                        text: "وِرْد"
                        font.family: Theme.kufi; font.pixelSize: 30; font.weight: Font.Bold
                        role: "orn"
                        Accessible.role: Accessible.Heading
                    }
                    Item { Layout.fillWidth: true }
                    AbstractButton {
                        id: streakPill
                        implicitHeight: 44
                        implicitWidth: pillRow.implicitWidth + 28
                        focusPolicy: Qt.StrongFocus
                        onClicked: window.show("stats")
                        Accessible.name: "سلسلة القراءة " + Format.daysText(store.streak) + "، افتح الإحصائيات"
                        background: Rectangle {
                            radius: 22
                            color: streakPill.down ? Theme.track : Theme.surface
                            border.width: 1; border.color: Theme.line
                            FocusRing { active: streakPill.visualFocus }
                        }
                        contentItem: RowLayout {
                            id: pillRow
                            spacing: 6
                            Icon { name: "flame"; size: 18; color: Theme.orn }
                            Txt { text: Format.daysText(store.streak); px: 14; semi: true }
                        }
                    }
                    IconButton {
                        iconName: "gear"; round: true
                        filled: window.view === "settings"
                        Accessible.name: "الإعدادات"
                        onClicked: window.openSettings()
                    }
                }

                // Tabs
                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: 16; Layout.rightMargin: 16
                    visible: window.view !== "settings"
                    implicitHeight: 52
                    radius: 16
                    color: Theme.surface
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 4
                        Repeater {
                            model: [["surahs", "السور"], ["ayah", "الآية"], ["stats", "الإحصائيات"]]
                            delegate: AbstractButton {
                                id: tab
                                required property var modelData
                                readonly property bool on: window.view === modelData[0]
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredWidth: 1
                                focusPolicy: Qt.StrongFocus
                                onClicked: window.show(modelData[0])
                                Accessible.name: modelData[1]
                                Accessible.checkable: true
                                Accessible.checked: on
                                background: Rectangle {
                                    radius: 12
                                    color: tab.on ? Theme.accent : "transparent"
                                    FocusRing { active: tab.visualFocus }
                                }
                                contentItem: Txt {
                                    text: tab.modelData[1]
                                    px: 14; semi: true
                                    color: tab.on ? Theme.accentText : Theme.muted
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: ({ surahs: 0, ayah: 1, stats: 2, settings: 3 })[window.view]

                    SurahsPage { onOpened: window.show("ayah") }
                    AyahPage {
                        id: ayahPage
                        onBack: window.show("surahs")
                        onFinished: window.show("surahs")
                    }
                    StatsPage {}
                    SettingsPage { onBack: window.openSettings() }
                }
            }

            Toast {
                id: toast
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 16
                anchors.topMargin: 72
                onActivated: if (window.view !== "ayah") window.show("ayah")
            }
        }
    }
}
