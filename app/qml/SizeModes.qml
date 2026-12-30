pragma Singleton
import QtQuick

// Grid sizes of the desktop widget, named "<rows>x<columns>".
//   1x1 glance, 1x2 current ayah, 2x2 reader, 3x2 full app, 2x3 list + reader
QtObject {
    id: root

    readonly property real cardSpacing: 12
    readonly property real cardHeight: 220

    readonly property real snapWidth1: 204    // two of these + spacing = snapWidth2
    readonly property real snapWidth2: 420
    readonly property real snapWidth3: 660

    readonly property string fallback: "3x2"
    readonly property var all: ["1x1", "1x2", "2x2", "3x2", "2x3"]

    // Fraction of one row that must be dragged before the height changes.
    readonly property real heightToggleFraction: 0.3

    function sanitize(mode) { return all.indexOf(mode) >= 0 ? mode : fallback }

    function rowsFor(mode) { return Number(sanitize(mode).charAt(0)) }

    function widthFor(mode) {
        switch (Number(sanitize(mode).charAt(2))) {
        case 1: return snapWidth1
        case 3: return snapWidth3
        default: return snapWidth2
        }
    }

    function heightFor(mode) {
        var rows = rowsFor(mode)
        return cardHeight * rows + cardSpacing * (rows - 1)
    }

    // Size for a drag of (dx, dy) that began at startMode. It depends only on the
    // arguments, so dragging back to the origin always restores the original size.
    function modeForDrag(startMode, dx, dy) {
        var width = widthFor(startMode) + dx
        if (width < (snapWidth1 + snapWidth2) / 2)
            return "1x1"
        if (width >= (snapWidth2 + snapWidth3) / 2)
            return "2x3"

        var steps = Math.floor(Math.abs(dy) / (cardHeight + cardSpacing)
                               + (1 - heightToggleFraction))
        var rows = rowsFor(startMode) + (dy < 0 ? -steps : steps)
        return Math.max(1, Math.min(3, rows)) + "x2"
    }
}
