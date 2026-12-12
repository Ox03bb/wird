import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Flickable {
    id: page
    signal back()
    property var store
    property var settings
    property var updateClient

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    contentWidth: width
    contentHeight: col.implicitHeight + 16
    ScrollBar.vertical: Scroll {}

    property bool pickAccount: false
    property bool renaming: false
    property string confirm: ""          // "" | "reset" | "delete"
    property string notice: ""

    function collapse() { pickAccount = false; renaming = false; confirm = ""; notice = "" }
    onVisibleChanged: if (!visible) collapse()

    readonly property var modes: [["light", "فاتح"], ["dark", "ليلي"], ["auto", "تلقائي"]]
    readonly property var sizes: [["s", "صغير"], ["m", "متوسط"], ["l", "كبير"]]
    readonly property var goalUnits: [["ayah", "آية"], ["page", "صفحة"], ["hizb", "حزب"]]
    readonly property bool resolvedDark: Theme.dark

    component Section: Card {
        id: sec
        default property alias content: inner.data
        property string title: ""
        Layout.fillWidth: true
        implicitHeight: inner.implicitHeight + 28
        ColumnLayout {
            id: inner
            anchors.fill: parent
            anchors.margins: 14
            spacing: 10
            Txt { text: sec.title; px: 13; semi: true; role: "muted" }
        }
    }

    ColumnLayout {
        id: col
        x: 16
        width: page.width - 32
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            IconButton {
                iconName: "arrow-right"
                Accessible.name: "العودة"
                onClicked: page.back()
            }
            Txt { text: "الإعدادات"; font.family: Theme.serif; font.pixelSize: 22; font.weight: Font.Bold }
        }

        // ---- Account ----
        Section {
            title: "الحساب"
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Rectangle {
                    width: 44; height: 44; radius: 22
                    color: Theme.accent
                    Txt {
                        anchors.centerIn: parent
                        text: store.accountName.replace(/^ال/, "").charAt(0)
                        color: Theme.accentText
                        font.family: Theme.serif; font.pixelSize: 20; font.weight: Font.Bold
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Txt { Layout.fillWidth: true; text: store.accountName; px: 14; semi: true; elide: Text.ElideRight }
                    Txt { text: "المقروء: " + Format.ayatText(store.totalRead); px: 12; role: "muted" }
                }
                ChoiceButton {
                    text: "تغيير الحساب"
                    onClicked: { page.confirm = ""; page.renaming = false; page.pickAccount = !page.pickAccount }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: page.pickAccount
                spacing: 6
                Repeater {
                    model: store.accounts
                    delegate: ChoiceButton {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        text: modelData.name + "  ·  " + Format.ayatText(modelData.totalRead)
                        selected: index === store.activeAccount
                        onClicked: { store.switchAccount(index); page.collapse() }
                    }
                }
                ChoiceButton {
                    Layout.fillWidth: true
                    text: "إضافة حساب"
                    enabled: store.accountCount < 12
                    onClicked: { store.addAccount(); page.collapse() }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    ChoiceButton {
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: "إعادة التسمية"
                        onClicked: { page.renaming = true; page.pickAccount = false; rename.text = store.accountName; rename.forceActiveFocus() }
                    }
                    ChoiceButton {
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: "حذف الحساب"
                        danger: true
                        enabled: store.accountCount > 1
                        onClicked: { page.confirm = "delete"; page.pickAccount = false }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: page.renaming
                spacing: 8
                Field {
                    id: rename
                    Layout.fillWidth: true
                    maximumLength: 30
                    Accessible.name: "اسم الحساب"
                    onAccepted: saveName.clicked()
                    Keys.onEscapePressed: page.renaming = false
                }
                ChoiceButton {
                    id: saveName
                    text: "حفظ"; selected: true
                    onClicked: { store.renameAccount(rename.text); page.renaming = false }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: page.confirm === "delete"
                spacing: 8
                Txt {
                    Layout.fillWidth: true
                    text: "سيُحذف الحساب «" + store.accountName + "» وكل تقدمه. لا يمكن التراجع."
                    px: 13; wrapMode: Text.WordWrap
                    Accessible.role: Accessible.AlertMessage
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    ChoiceButton { Layout.fillWidth: true; Layout.preferredWidth: 1; text: "إلغاء"; onClicked: page.confirm = "" }
                    ChoiceButton {
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: "نعم، احذف"; danger: true; selected: true
                        onClicked: { store.removeAccount(); page.collapse() }
                    }
                }
            }
        }

        // ---- Appearance ----
        Section {
            title: "المظهر"
            Txt { text: "نمط الألوان"; px: 14; semi: true }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8; rowSpacing: 8
                Repeater {
                    model: Theme.styleIds
                    delegate: AbstractButton {
                        id: sw
                        required property string modelData
                        readonly property bool on: settings.style === modelData
                        readonly property var pal: Theme.paletteOf(modelData, page.resolvedDark)
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 48
                        focusPolicy: Qt.StrongFocus
                        Accessible.name: Theme.styles[modelData].label
                        Accessible.checkable: true
                        Accessible.checked: on
                        onClicked: settings.style = modelData
                        background: Rectangle {
                            radius: 12
                            color: sw.down ? Theme.track : "transparent"
                            border.width: 2
                            border.color: sw.on ? Theme.accent : Theme.line
                            FocusRing { active: sw.visualFocus }
                        }
                        contentItem: RowLayout {
                            spacing: 8
                            Item { Layout.preferredWidth: 2 }
                            Rectangle {
                                width: 26; height: 26; radius: 13
                                color: sw.pal.bg
                                border.width: 1; border.color: Theme.line
                                Rectangle { anchors.centerIn: parent; width: 14; height: 14; radius: 7; color: sw.pal.accent }
                            }
                            Txt { Layout.fillWidth: true; text: Theme.styles[sw.modelData].label; px: 13; semi: true }
                        }
                    }
                }
            }
            Txt { text: "الوضع"; px: 14; semi: true; Layout.topMargin: 4 }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: page.modes
                    delegate: ChoiceButton {
                        required property var modelData
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: modelData[1]
                        selected: settings.mode === modelData[0]
                        onClicked: settings.mode = modelData[0]
                    }
                }
            }
            Txt {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                px: 12; role: "muted"
                text: settings.mode === "auto"
                      ? "يتبع ألوان النظام، وهو الآن " + (Theme.dark ? "ليلي" : "فاتح")
                      : "اختر «تلقائي» ليتبع إعداد النظام"
            }
        }

        // ---- Reading ----
        Section {
            title: "القراءة"
            RowLayout {
                Layout.fillWidth: true
                Txt { text: "وردك اليومي"; px: 14; semi: true }
                Item { Layout.fillWidth: true }
                Stepper {
                    value: store.dailyGoal
                    from: 1; to: store.dailyGoalMax
                    display: Format.dailyGoalText(store.dailyGoalUnit, value)
                    decreaseLabel: "تقليل ورد اليوم"
                    increaseLabel: "زيادة ورد اليوم"
                    onMoved: (v) => store.dailyGoal = v
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: page.goalUnits
                    delegate: ChoiceButton {
                        required property var modelData
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: modelData[1]
                        selected: store.dailyGoalUnit === modelData[0]
                        onClicked: store.dailyGoalUnit = modelData[0]
                    }
                }
            }
            Txt { text: "حجم خط الآيات"; px: 14; semi: true }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: page.sizes
                    delegate: ChoiceButton {
                        required property var modelData
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: modelData[1]
                        selected: settings.fontSize === modelData[0]
                        onClicked: settings.fontSize = modelData[0]
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Txt { text: "تذكير يومي"; px: 14; semi: true }
                Item { Layout.fillWidth: true }
                ChoiceButton {
                    text: settings.reminderEnabled ? "مفعّل" : "متوقف"
                    selected: settings.reminderEnabled
                    implicitWidth: 80
                    onClicked: settings.reminderEnabled = !settings.reminderEnabled
                    Accessible.name: "التذكير اليومي"
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                visible: settings.reminderEnabled
                spacing: 8
                Txt { text: "وقت التذكير"; px: 13; role: "muted" }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 16
                    LayoutMirroring.enabled: false      // time reads left-to-right: HH : MM
                    Stepper {
                        value: settings.reminderHour; from: 0; to: 23
                        display: ("0" + value).slice(-2)
                        valueWidth: 36
                        decreaseLabel: "إنقاص الساعة"; increaseLabel: "زيادة الساعة"
                        onMoved: (v) => settings.reminderHour = v
                    }
                    Txt { text: ":"; px: 18; semi: true }
                    Stepper {
                        value: settings.reminderMinute; from: 0; to: 59; step: 5
                        display: ("0" + value).slice(-2)
                        valueWidth: 36
                        decreaseLabel: "إنقاص الدقائق"; increaseLabel: "زيادة الدقائق"
                        onMoved: (v) => settings.reminderMinute = v
                    }
                }
                Txt {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    px: 12; role: "muted"
                    text: "يظهر التذكير أثناء تشغيل التطبيق (يمكن تصغيره) ما لم تُتمّ وردك."
                }
            }
        }

        // ---- Progress ----
        Section {
            title: "التقدم"
            ChoiceButton {
                Layout.fillWidth: true
                visible: page.confirm !== "reset"
                text: "إعادة تعيين التقدم"
                danger: true
                onClicked: { page.confirm = "reset"; page.notice = "" }
            }
            ColumnLayout {
                Layout.fillWidth: true
                visible: page.confirm === "reset"
                spacing: 8
                Txt {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    px: 13
                    text: "سيُمحى تقدم «" + store.accountName + "» كله: الآيات المقروءة وسلسلة الأيام. لا يمكن التراجع."
                    Accessible.role: Accessible.AlertMessage
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    ChoiceButton { Layout.fillWidth: true; Layout.preferredWidth: 1; text: "إلغاء"; onClicked: page.confirm = "" }
                    ChoiceButton {
                        Layout.fillWidth: true; Layout.preferredWidth: 1
                        text: "نعم، امحُ التقدم"; danger: true; selected: true
                        onClicked: { store.resetProgress(); page.confirm = ""; page.notice = "تم مسح التقدم." }
                    }
                }
            }
            Txt { visible: page.notice !== ""; text: page.notice; px: 12; role: "muted"; Accessible.role: Accessible.StaticText }
        }

        Section {
            title: "التحديثات"
            visible: updateClient && updateClient.updateSupported
            Txt {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                px: 12
                role: "muted"
                text: updateClient.updateStatus
            }
            ChoiceButton {
                Layout.fillWidth: true
                text: "التحقق من وجود تحديث"
                enabled: !updateClient.checkingUpdates && !updateClient.installingUpdate
                onClicked: updateClient.checkForUpdates()
            }
            ChoiceButton {
                Layout.fillWidth: true
                visible: updateClient.updateAvailable
                text: "تثبيت التحديث " + updateClient.latestVersion
                selected: true
                enabled: !updateClient.checkingUpdates && !updateClient.installingUpdate
                onClicked: updateClient.installUpdate()
            }
        }

        // ---- About ----
        Section {
            title: "حول التطبيق"
            Txt { text: "وِرْد " + Qt.application.version; px: 14; semi: true }
            Txt {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                px: 12; role: "muted"
                text: "نص القرآن الكريم (الرسم العثماني) من مشروع تنزيل."
            }
            ChoiceButton {
                Layout.fillWidth: true
                text: "tanzil.net"
                onClicked: Qt.openUrlExternally("https://tanzil.net")
            }
            ChoiceButton {
                Layout.fillWidth: true
                text: "المستودع على GitHub"
                Accessible.name: "فتح مستودع وِرْد على GitHub"
                onClicked: Qt.openUrlExternally("https://github.com/Ox03bb/wird")
            }
        }
    }
}
