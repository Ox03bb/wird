pragma ComponentBehavior: Bound

import QtQuick
import org.kde.plasma.plasmoid
import WirdClient
import WirdUI

PlasmoidItem {
    id: applet

    implicitWidth: 420
    implicitHeight: 680

    fullRepresentation: WirdWidget {
        implicitWidth: 420
        implicitHeight: 680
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

    WirdClient {
        id: client
        Component.onCompleted: client.start()
    }
}
