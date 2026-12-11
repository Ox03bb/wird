import QtQuick

Rectangle {
    property bool active: false
    anchors.fill: parent
    anchors.margins: -3
    radius: parent.radius + 3
    color: "transparent"
    border.width: 2
    border.color: Theme.accent
    visible: active
}
