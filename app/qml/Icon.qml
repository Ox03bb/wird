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
        "flame": "M12 3c1 4 6 6 6 11a6 6 0 0 1-12 0c0-2.5 1.5-4 2.5-5 .3 1.8 1.2 2.6 2 3C11 9 10.5 6 12 3z",
        "gear": "M15 12a3 3 0 1 1-6 0 3 3 0 0 1 6 0zM19 12a7 7 0 1 1-14 0 7 7 0 0 1 14 0z"
                + "M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1",
        "check": "M5 12l5 5 9-10",
        "menu": "M4 6h16M4 12h16M4 18h16",
        "bars": "M5 20v-6M12 20V9M19 20V4",
        "sliders": "M4 6h16M4 12h16M4 18h16M9 4v4M15 10v4M9 16v4",
        "plus": "M5 12h14M12 5v14",
        "minus": "M5 12h14",
        "list": "M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01",
        "grid":"M4 4h6v6H4zM6 6h2v2H6zM14 4h6v6h-6zM16 6h2v2h-2zM4 14h6v6H4zM6 16h2v2H6zM14 14h6v6h-6zM16 16h2v2h-2z"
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
