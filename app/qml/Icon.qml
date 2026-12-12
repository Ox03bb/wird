import QtQuick
import QtQuick.Shapes

// Stroke icon drawn from 24x24 SVG path data (same glyphs as the design).
Item {
    id: root
    property string name: ""
    property color color: Theme.text
    property real strokeWidth: 2
    property real size: 20
    implicitWidth: size
    implicitHeight: size

    readonly property var paths: ({
        "arrow-right": "M5 12h14M13 6l6 6-6 6",
        "arrow-left": "M19 12H5M11 6l-6 6 6 6",
        "close": "M6 6l12 12M18 6L6 18",
        "flame": "M12 3c1 4 6 6 6 11a6 6 0 0 1-12 0c0-2.5 1.5-4 2.5-5 .3 1.8 1.2 2.6 2 3C11 9 10.5 6 12 3z",
        "gear": "M15 12a3 3 0 1 1-6 0 3 3 0 0 1 6 0zM19 12a7 7 0 1 1-14 0 7 7 0 0 1 14 0z"
                + "M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1",
        "check": "M5 12l5 5 9-10",
        "plus": "M5 12h14M12 5v14",
        "minus": "M5 12h14",
        "list": "M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01",
        "grid": "M5 3h4a2 2 0 0 1 2 2v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2zM15 3h4a2 2 0 0 1 2 2v4a2 2 0 0 1-2 2h-4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2zM5 13h4a2 2 0 0 1 2 2v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4a2 2 0 0 1 2-2zM15 13h4a2 2 0 0 1 2 2v4a2 2 0 0 1-2 2h-4a2 2 0 0 1-2-2v-4a2 2 0 0 1 2-2z"
    })

    Shape {
        width: 24; height: 24
        scale: root.width / 24
        transformOrigin: Item.TopLeft
        layer.enabled: true
        layer.samples: 4
        ShapePath {
            strokeColor: root.color
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.paths[root.name] || "" }
        }
    }
}
