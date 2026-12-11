import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// - [value] +  control with press-and-hold repeat.
RowLayout {
    id: root
    property int value: 0
    property int from: 0
    property int to: 100
    property int step: 1
    property string display: String(value)
    property string decreaseLabel: ""
    property string increaseLabel: ""
    property real valueWidth: 64
    signal moved(int newValue)
    spacing: 8

    function bump(d) {
        var v = Math.max(from, Math.min(to, value + d))
        if (v !== value) moved(v)
    }

    IconButton {
        iconName: "minus"
        Accessible.name: root.decreaseLabel
        enabled: root.value > root.from
        autoRepeat: true
        onClicked: root.bump(-root.step)
    }
    Txt {
        Layout.minimumWidth: root.valueWidth
        text: root.display
        horizontalAlignment: Text.AlignHCenter
        Accessible.role: Accessible.StaticText
    }
    IconButton {
        iconName: "plus"
        Accessible.name: root.increaseLabel
        enabled: root.value < root.to
        autoRepeat: true
        onClicked: root.bump(root.step)
    }
}
