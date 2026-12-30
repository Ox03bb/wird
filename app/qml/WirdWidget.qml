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
    property bool connected: false
    property bool loading: true
    property string error: ""
    property string resourcePrefix: "qrc:/qt/qml/WirdUI"
    property real backgroundRadius: 30
    signal alertRequested(int msec)

    // Which layout to show; see SizeModes. The default is the full app.
    property string sizeMode: SizeModes.fallback
    readonly property string mode: SizeModes.sanitize(sizeMode)
    readonly property bool compact: mode === "1x1" || mode === "1x2"
    readonly property bool split: mode === "2x3"
    readonly property bool full: mode === "3x2"
    readonly property bool mini: mode === "mini"

    onErrorChanged: if (!loading && connected && error !== "") toast.show(error)

    property string view: "surahs"
    property string backView: "surahs"
    property bool initialViewChosen: false

    function chooseInitialView() {
        if (initialViewChosen || loading || !connected)
            return
        initialViewChosen = true
        if (store.totalRead > 0)
            view = "ayah"
    }

    onConnectedChanged: chooseInitialView()
    onLoadingChanged: chooseInitialView()
    Component.onCompleted: chooseInitialView()

    function show(v) { view = v }
    // Reduced sizes have no stats or settings, so those fall back to the list.
    readonly property string shownView: full || mini || view === "ayah" ? view : "surahs"
    readonly property bool ayahActive: split || mode === "1x2" || (!compact && shownView === "ayah")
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

    Shortcut { sequences: ["Left"]; enabled: widget.ayahActive; onActivated: ayahPage.next() }
    Shortcut { sequences: ["Right"]; enabled: widget.ayahActive && store.currentAyah > 1; onActivated: ayahPage.previous() }
    Shortcut { sequences: ["Escape"]; enabled: widget.shownView === "settings" || (!widget.split && !widget.compact && widget.shownView === "ayah")
               onActivated: widget.view === "settings" ? widget.openSettings() : widget.show("surahs") }
    Shortcut { sequences: ["Ctrl+,"]; enabled: widget.full || widget.mini; onActivated: widget.openSettings() }

    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: true
        LayoutMirroring.childrenInherit: true

        // Keep a comfortable reading width on large windows.
        Item {
            id: frame
            // The mini layout sets its own margins.
            width: widget.mini ? parent.width : Math.min(parent.width - 24, widget.split ? SizeModes.snapWidth3 : 560)
            height: parent.height - (widget.mini ? 8 : 24)
            anchors.centerIn: parent
            clip: true

            CompactView {
                anchors.fill: parent
                visible: widget.compact
                tiny: widget.mode === "1x1"
                store: widget.store
                quran: widget.quran
                onNext: ayahPage.next()
                onPrevious: ayahPage.previous()
            }

            ColumnLayout {
                anchors.fill: parent
                visible: !widget.compact
                spacing: 8

                // Mini header: logo, then list, stats and settings
                RowLayout {
                    visible: widget.mini
                    Layout.fillWidth: true
                    Layout.leftMargin: 13; Layout.rightMargin: 13
                    Layout.topMargin: 6
                    spacing: 0
                    AbstractButton {
                        implicitHeight: 30
                        implicitWidth: logo.implicitWidth
                        focusPolicy: Qt.StrongFocus
                        onClicked: widget.show("ayah")
                        Accessible.name: "العودة إلى الآية"
                        contentItem: RowLayout {
                            id: logo
                            spacing: 6
                            Ornament { size: 26; label: "" }
                            Txt {
                                text: "وِرْد"
                                font.family: Theme.kufi; font.pixelSize: 19; font.weight: Font.Bold
                                role: "orn"
                            }
                        }
                    }
                    Item { Layout.fillWidth: true }
                    Repeater {
                        model: [["surahs", "menu", "السور"], ["stats", "bars", "الإحصائيات"],
                                ["settings", "sliders", "الإعدادات"]]
                        delegate: AbstractButton {
                            id: nav
                            required property var modelData
                            readonly property bool on: widget.view === modelData[0]
                            implicitWidth: 30
                            implicitHeight: 30
                            focusPolicy: Qt.StrongFocus
                            // Pressing the open page again goes back to the ayah.
                            onClicked: widget.show(on ? "ayah" : modelData[0])
                            Accessible.name: modelData[2]
                            background: Rectangle {
                                radius: 8
                                color: nav.down ? Theme.track : "transparent"
                                FocusRing { active: nav.visualFocus }
                            }
                            contentItem: Item {
                                Icon {
                                    anchors.centerIn: parent
                                    name: nav.modelData[1]
                                    strokeWidth: name === "bars" ? 3 : 2
                                    size: 18
                                    color: nav.on ? Theme.accent : Theme.muted
                                }
                            }
                        }
                    }
                }

                // Header: logo, streak, settings
                RowLayout {
                    visible: widget.full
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
                    visible: widget.full && widget.view !== "settings"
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

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    // Invisible items take no space, so one page shows at a
                    // time, except in 2x3 where the list and reader share it.
                    SurahsPage {
                        Layout.fillWidth: !widget.split
                        Layout.preferredWidth: widget.split ? 260 : 1
                        Layout.fillHeight: true
                        visible: widget.split || widget.shownView === "surahs"
                        showResume: !widget.mini
                        store: widget.store
                        quran: widget.quran
                        settings: widget.settings
                        onOpened: widget.show("ayah")
                    }
                    AyahPage {
                        id: ayahPage
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.fillHeight: true
                        visible: widget.split || (!widget.mini && widget.shownView === "ayah")
                        showBack: !widget.split
                        store: widget.store
                        quran: widget.quran
                        onBack: widget.show("surahs")
                        onFinished: widget.show("surahs")
                    }
                    MiniView {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.fillHeight: true
                        visible: widget.mini && widget.shownView === "ayah"
                        store: widget.store
                        quran: widget.quran
                        onNext: ayahPage.next()
                        onPrevious: ayahPage.previous()
                    }
                    StatsPage {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.fillHeight: true
                        visible: widget.shownView === "stats"
                        store: widget.store
                    }
                    SettingsPage {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.fillHeight: true
                        visible: widget.shownView === "settings"
                        store: widget.store
                        settings: widget.settings
                        updateClient: widget.backendClient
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
                anchors.topMargin: widget.full ? 72 : widget.mini ? 40 : 8
                onActivated: if (widget.view !== "ayah") widget.show("ayah")
            }
        }
    }
}
