import QtQuick
import QtQuick.Controls

// Slim vertical scrollbar: use as  ScrollBar.vertical: Scroll {}
ScrollBar {
    id: bar
    policy: ScrollBar.AsNeeded
    implicitWidth: 6
    contentItem: Rectangle {
        implicitWidth: 4
        radius: 2
        color: Theme.line
        opacity: bar.active ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 150 } }
    }
    background: null
}
