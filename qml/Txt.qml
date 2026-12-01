import QtQuick

// Themed text. role: text | muted | accent | orn
Text {
    property string role: "text"
    property real px: 14
    property bool semi: false
    color: role === "muted" ? Theme.muted : role === "accent" ? Theme.accent
         : role === "orn" ? Theme.orn : Theme.text
    font.family: Theme.ui
    font.pixelSize: px
    font.weight: semi ? Font.DemiBold : Font.Normal
}
