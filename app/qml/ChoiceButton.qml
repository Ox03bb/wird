import QtQuick
import QtQuick.Controls

// Segmented-choice / secondary button (min 44px). selected = accent-filled.
AbstractButton {
    id: control
    property bool selected: false
    property bool danger: false
    property bool dashed: false
    property real fontPx: 13
    implicitHeight: 44
    implicitWidth: label.implicitWidth + 24
    focusPolicy: Qt.StrongFocus
    Accessible.checkable: true
    Accessible.checked: selected

    readonly property color tone: danger ? Theme.danger : Theme.text

    background: Rectangle {
        radius: 12
        color: control.selected ? Theme.accent : (control.down ? Theme.track : "transparent")
        border.width: 1
        border.color: control.selected ? Theme.accent : (control.danger ? Theme.danger : Theme.line)
        FocusRing { active: control.visualFocus }
    }
    contentItem: Txt {
        id: label
        text: control.text
        px: control.fontPx; semi: true
        color: control.selected ? Theme.accentText : control.tone
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
