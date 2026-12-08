import QtQuick
import Quickshell
import WirdClient
import WirdUI

PanelWindow {
    id: window

    implicitWidth: 420
    implicitHeight: 760

    anchors {
        top: true
        right: true
    }

    margins {
        top: 50
        right: 20
    }

    visible: true
    color: "transparent"

    WirdClient {
        id: client
        Component.onCompleted: start()
    }

    WirdWidget {
        anchors.fill: parent

        store: client.progress
        settings: client.settings
        quran: client.quran
        reminder: client.reminder
        backendClient: client

        connected: client.connected
        loading: client.loading
        error: client.error

        resourcePrefix: "qrc:/qt/qml/WirdUI"
    }
}
