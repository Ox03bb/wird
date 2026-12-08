import QtQuick

// Thin progress bar. value: 0..1
Rectangle {
    property real value: 0
    property real barHeight: 4
    implicitHeight: barHeight
    radius: height / 2
    color: Theme.track
    clip: true
    Rectangle {
        height: parent.height
        width: parent.width * Math.max(0, Math.min(1, parent.value))
        radius: parent.radius
        color: Theme.accent
        anchors.left: parent.left       // mirrored: fills from the right in RTL
    }
}
