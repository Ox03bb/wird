import QtQuick
import QtQuick.Shapes

// Eight-pointed rub-el-hizb ornament (square + rotated square) with a centred label.
Item {
    id: root
    property string label: ""
    property color color: Theme.orn
    property color labelColor: Theme.text
    property real size: 40
    property real labelSize: 11
    property bool labelBold: true
    property string labelFamily: Theme.ui
    implicitWidth: size
    implicitHeight: size

    Shape {
        width: 40; height: 40
        scale: root.width / 40
        transformOrigin: Item.TopLeft
        layer.enabled: true
        layer.samples: 4
        ShapePath {
            strokeColor: root.color
            strokeWidth: 1
            fillColor: "transparent"
            PathSvg { path: "M8 8H32V32H8Z" }
        }
        ShapePath {
            strokeColor: root.color
            strokeWidth: 1
            fillColor: "transparent"
            PathSvg { path: "M20 3.03L36.97 20L20 36.97L3.03 20Z" }
        }
    }
    Text {
        anchors.centerIn: parent
        text: root.label
        color: root.labelColor
        font.family: root.labelFamily
        font.pixelSize: root.labelSize
        font.weight: root.labelBold ? Font.Bold : Font.Normal
    }
}
