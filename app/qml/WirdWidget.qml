import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: widget
    clip: true
    property var store
    property var settings
    property var quran
    property var reminder
    property var backendClient
    property var hostWindow
    property bool windowsWidget: false
    property bool connected: false
    property bool loading: true
    property string error: ""
    property string resourcePrefix: "qrc:/qt/qml/WirdUI"
    property real backgroundRadius: 30
    signal alertRequested(int msec)

    onErrorChanged: if (!loading && connected && error !== "") toast.show(error)

    property string view: "surahs"
    property string backView: "surahs"

    function show(v) { view = v }
    function openSettings() {
        if (view === "settings") { view = backView; return }
        backView = view
        view = "settings"
    }

    FontLoader { source: widget.resourcePrefix + "/fonts/Amiri-Regular.ttf" }
    FontLoader { source: widget.resourcePrefix + "/fonts/Amiri-Bold.ttf" }
    FontLoader { source: widget.resourcePrefix + "/fonts/AmiriQuran-Regular.ttf" }
    FontLoader { source: widget.resourcePrefix + "/fonts/IBMPlexSansArabic-Regular.ttf" }
    FontLoader { source: widget.resourcePrefix + "/fonts/IBMPlexSansArabic-SemiBold.ttf" }
    FontLoader { source: widget.resourcePrefix + "/fonts/ReemKufi-Bold.ttf" }

    Rectangle {
        clip: true
        anchors.fill: parent
        radius: widget.backgroundRadius
        color: Theme.bg
    }

    Rectangle {
        anchors.fill: parent
        z: 100
        visible: widget.loading
        radius: widget.backgroundRadius
        color: Theme.bg
        Txt {
            anchors.centerIn: parent
            text: "جارٍ الاتصال بالخدمة…"
            role: "muted"
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        z: 101
        height: 44
        visible: !widget.loading && !widget.connected
        radius: widget.backgroundRadius
        color: Theme.danger
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            Txt {
                Layout.fillWidth: true
                text: widget.error === "" ? "الخدمة غير متصلة" : widget.error
                color: "white"
                px: 12
                elide: Text.ElideRight
            }
            ActionButton {
                text: "إعادة الاتصال"
                onClicked: widget.backendClient.retryConnection()
            }
        }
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
            widget.alertRequested(0)
        }
    }

    Shortcut { sequences: ["Left"]; enabled: widget.view === "ayah"; onActivated: ayahPage.next() }
    Shortcut { sequences: ["Right"]; enabled: widget.view === "ayah" && store.currentAyah > 1; onActivated: ayahPage.previous() }
    Shortcut { sequences: ["Escape"]; enabled: widget.view === "settings" || widget.view === "ayah"
               onActivated: widget.view === "settings" ? widget.openSettings() : widget.show("surahs") }
    Shortcut { sequences: ["Ctrl+,"]; onActivated: widget.openSettings() }

    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: true
        LayoutMirroring.childrenInherit: true

        // Keep a comfortable reading width on large windows.
        Item {
            id: frame
            width: Math.min(parent.width - 24, 560)
            height: parent.height - 24
            anchors.centerIn: parent
            clip: true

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
                    Item {
                        Layout.fillWidth: true
                        DragHandler {
                            enabled: widget.windowsWidget
                            target: null
                            onActiveChanged: if (active) widget.hostWindow.startSystemMove()
                        }
                    }
                    AbstractButton {
                        id: streakPill
                        implicitHeight: 44
                        implicitWidth: pillRow.implicitWidth + 28
                        focusPolicy: Qt.StrongFocus
                        onClicked: widget.show("stats")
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
                        visible: widget.windowsWidget
                        iconName: "close"
                        round: true
                        Accessible.name: "إغلاق وِرْد"
                        onClicked: Qt.quit()
                    }
                    IconButton {
                        iconName: "gear"; round: true
                        filled: widget.view === "settings"
                        Accessible.name: "الإعدادات"
                        onClicked: widget.openSettings()
                    }
                }

                // Tabs
                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: 16; Layout.rightMargin: 16
                    visible: widget.view !== "settings"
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
                                readonly property bool on: widget.view === modelData[0]
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredWidth: 1
                                focusPolicy: Qt.StrongFocus
                                onClicked: widget.show(modelData[0])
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
                    currentIndex: ({ surahs: 0, ayah: 1, stats: 2, settings: 3 })[widget.view]

                    SurahsPage {
                        store: widget.store
                        quran: widget.quran
                        settings: widget.settings
                        onOpened: widget.show("ayah")
                    }
                    AyahPage {
                        id: ayahPage
                        store: widget.store
                        quran: widget.quran
                        onBack: widget.show("surahs")
                        onFinished: widget.show("surahs")
                    }
                    StatsPage { store: widget.store }
                    SettingsPage {
                        store: widget.store
                        settings: widget.settings
                        onBack: widget.openSettings()
                    }
                }
            }

            Toast {
                id: toast
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 16
                anchors.topMargin: 72
                onActivated: if (widget.view !== "ayah") widget.show("ayah")
            }
        }
    }
}
