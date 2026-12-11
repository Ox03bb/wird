import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Big 52px action button. primary = accent-filled, otherwise outlined.
AbstractButton {
    id: control
    property bool primary: false
    property string iconName: ""
    implicitHeight: 52
    focusPolicy: Qt.StrongFocus
    opacity: enabled ? 1 : 0.4

    background: Rectangle {
        radius: 16
        color: control.primary ? Theme.accent : (control.down ? Theme.track : "transparent")
        border.width: control.primary ? 0 : 1
        border.color: Theme.line
        FocusRing { active: control.visualFocus }
    }
    contentItem: RowLayout {
        spacing: 8
        Item { Layout.fillWidth: true }
        Txt {
            text: control.text
            px: 15; semi: true
            color: control.primary ? Theme.accentText : Theme.text
        }
        Icon {
            visible: control.iconName !== ""
            name: control.iconName
            size: 18
            color: control.primary ? Theme.accentText : Theme.text
        }
        Item { Layout.fillWidth: true }
    }
}
