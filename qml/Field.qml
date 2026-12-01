import QtQuick
import QtQuick.Controls

// Single-line themed text field.
TextField {
    id: control
    implicitHeight: 44
    leftPadding: 16
    rightPadding: 16
    color: Theme.text
    placeholderTextColor: Theme.muted
    selectionColor: Theme.accent
    selectedTextColor: Theme.accentText
    font.family: Theme.ui
    font.pixelSize: 14
    verticalAlignment: TextInput.AlignVCenter
    background: Rectangle {
        radius: 12
        color: Theme.surface
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? Theme.accent : Theme.line
    }
}
