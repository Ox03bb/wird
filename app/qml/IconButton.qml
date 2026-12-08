import QtQuick
import QtQuick.Controls

// 44x44 outlined (or filled) icon button.
AbstractButton {
    id: control
    property string iconName: ""
    property bool filled: false
    property bool round: false
    property bool outlined: true
    implicitWidth: 44
    implicitHeight: 44
    focusPolicy: Qt.StrongFocus
    Accessible.name: text
    opacity: enabled ? 1 : 0.4

    background: Rectangle {
        radius: control.round ? width / 2 : 12
        color: control.filled ? Theme.accent : (control.down ? Theme.track : "transparent")
        border.width: control.outlined || control.filled ? 1 : 0
        border.color: control.filled ? Theme.accent : Theme.line
        FocusRing { active: control.visualFocus }
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: control.iconName
            size: 20
            color: control.filled ? Theme.accentText : Theme.text
        }
    }
}
