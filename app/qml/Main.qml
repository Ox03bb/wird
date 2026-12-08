import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    width: 420
    height: 760
    minimumWidth: 340
    minimumHeight: 560
    visible: true
    title: "وِرْد"
    color: Theme.bg
    font.family: Theme.ui

    WirdWidget {
        anchors.fill: parent
        objectName: "screenshotWidget"
        store: progressBackend
        settings: settingsBackend
        quran: quranBackend
        reminder: reminderBackend
        backendClient: wird
        connected: wird.connected
        loading: wird.loading
        error: wird.error
        resourcePrefix: "qrc:/qt/qml/Wird"
        onAlertRequested: window.alert(msec)
    }
}
