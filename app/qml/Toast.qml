import QtQuick
import QtQuick.Controls

// Transient message banner at the top of the window.
Rectangle {
    id: root
    property alias text: label.text
    signal activated()
    function show(message) {
        label.text = message
        visible = true
        hideTimer.restart()
    }
    visible: false
    height: label.implicitHeight + 24
    radius: 14
    color: Theme.accent
    z: 100

    Txt {
        id: label
        anchors.fill: parent
        anchors.margins: 12
        color: Theme.accentText
        px: 14; semi: true
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    MouseArea {
        anchors.fill: parent
        onClicked: { root.visible = false; root.activated() }
    }
    Timer { id: hideTimer; interval: 6000; onTriggered: root.visible = false }
    Accessible.role: Accessible.AlertMessage
    Accessible.name: label.text
}
