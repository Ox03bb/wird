pragma Singleton
import QtQuick

// Palettes ported from design/ui.html. Inputs are bound from Main.qml.
QtObject {
    id: root

    property SystemPalette systemPalette: SystemPalette {
        colorGroup: SystemPalette.Active
    }

    property string style: "brown"      // brown | red | honey | blue
    property string mode: "auto"        // light | dark | auto
    property bool systemDark: false
    property string fontSize: "m"       // s | m | l

    readonly property bool dark: mode === "dark" || (mode === "auto" && systemDark)
    readonly property real fontScale: fontSize === "s" ? 0.85 : fontSize === "l" ? 1.18 : 1.0

    readonly property var paper: ({ bg: "#EEDFB6", surface: "#F6EBCB", line: "#D2BA82", track: "#E0CB98",
                                    text: "#2E1F0E", muted: "#65502C", onAccent: "#FBF2D9", danger: "#9B1C1C" })
    readonly property var leather: ({ bg: "#1B130B", surface: "#281D11", line: "#4A3822", track: "#44321E",
                                      text: "#EFE1BD", muted: "#BCA67C", onAccent: "#1B130B", danger: "#FF9B8F" })

    function merge(base, extra) {
        var o = {}
        for (var k in base) o[k] = base[k]
        for (var j in extra) o[j] = extra[j]
        return o
    }

    readonly property var styles: ({
        brown: {
            label: "رَقّ بني",
            light: { bg: "#F2EBDD", surface: "#FCF9F1", line: "#D8CCB5", track: "#E9DFC9",
                     text: "#342B20", muted: "#776A56", accent: "#72502B", onAccent: "#FFF9EF",
                     orn: "#9A6540", danger: "#9E3D32",
                     h: ["#E9DFC9", "#D5C2A0", "#B89B70", "#94734A", "#704F2D"] },
            dark: { bg: "#1B1814", surface: "#26211B", line: "#494035", track: "#383128",
                    text: "#F0E7D7", muted: "#BFB29B", accent: "#D0A66B", onAccent: "#241A0D",
                    orn: "#D29A72", danger: "#F09288",
                    h: ["#383128", "#574632", "#806744", "#AD8754", "#D0A66B"] } },
        red: {
            label: "رَقّ أحمر",
            light: { bg: "#F5ECEB", surface: "#FFFAF8", line: "#DEC9C8", track: "#EEDCDA",
                     text: "#382629", muted: "#795E61", accent: "#914957", onAccent: "#FFF8F5",
                     orn: "#A65B4D", danger: "#A33438",
                     h: ["#EEDCDA", "#DCC1BE", "#C59691", "#A96D6D", "#874953"] },
            dark: { bg: "#20171B", surface: "#2D2026", line: "#523943", track: "#402D35",
                    text: "#F3E8E8", muted: "#C9AEB4", accent: "#D88B91", onAccent: "#2A171D",
                    orn: "#E2A58A", danger: "#FF9B91",
                    h: ["#402D35", "#62404A", "#89535B", "#B36C70", "#D88B91"] } },
        honey: {
            label: "رَقّ عسلي",
            light: merge(paper, { accent: "#825507", orn: "#8E2A18", h: ["#E4D2A4", "#B8923F", "#9E7724", "#835C10", "#664404"] }),
            dark: merge(leather, { accent: "#EBC456", orn: "#E28A6C", h: ["#3A2B19", "#6C571C", "#8F7424", "#BA9630", "#EDC75A"] }) },
        blue: {
            label: "أزرق مذهّب",
            light: { bg: "#F4F6FB", surface: "#FFFFFF", line: "#D5DBEB", track: "#E3E7F3", text: "#14203F", muted: "#4F5A78",
                     accent: "#855F10", onAccent: "#FFFFFF", orn: "#855F10", danger: "#9B1C1C",
                     h: ["#E6EAF4", "#E6D3A4", "#C9A95F", "#A07D2B", "#6B4C0C"] },
            dark: { bg: "#101B38", surface: "#17244A", line: "#2C3D6B", track: "#2A3A66", text: "#EEF1FA", muted: "#A9B4D3",
                    accent: "#E0B865", onAccent: "#14100A", orn: "#E0B865", danger: "#FF9B8F",
                    h: ["#26365F", "#5C4F32", "#8C743A", "#BA974A", "#F0CB78"] } }
    })
    readonly property var styleIds: ["brown", "red", "honey", "blue"]

    function paletteOf(id, isDark) { return styles[id][isDark ? "dark" : "light"] }
    readonly property var systemColors: {
        var accent = systemPalette["accent"]
        if (accent === undefined)
            accent = systemPalette.highlight
        var tint = Qt.rgba(accent.r, accent.g, accent.b, 0.22)
        var danger = dark ? "#FF9B91" : "#9B1C1C"
        return {
            bg: systemPalette.window,
            surface: systemPalette.base,
            line: systemPalette.mid,
            track: systemPalette.alternateBase,
            text: systemPalette.windowText,
            muted: dark ? Qt.lighter(systemPalette.windowText, 1.35)
                        : Qt.darker(systemPalette.windowText, 1.35),
            accent: accent,
            onAccent: systemPalette.highlightedText,
            orn: accent,
            danger: danger,
            h: [
                systemPalette.alternateBase,
                Qt.tint(systemPalette.alternateBase, tint),
                Qt.tint(systemPalette.alternateBase, Qt.rgba(accent.r, accent.g, accent.b, 0.4)),
                Qt.tint(systemPalette.alternateBase, Qt.rgba(accent.r, accent.g, accent.b, 0.62)),
                Qt.tint(systemPalette.alternateBase, Qt.rgba(accent.r, accent.g, accent.b, 0.84))
            ]
        }
    }
    readonly property var p: mode === "auto" ? systemColors : paletteOf(style, dark)

    readonly property color bg: p.bg
    readonly property color surface: p.surface
    readonly property color line: p.line
    readonly property color track: p.track
    readonly property color text: p.text
    readonly property color muted: p.muted
    readonly property color accent: p.accent
    readonly property color accentText: p.onAccent
    readonly property color orn: p.orn
    readonly property color danger: p.danger
    readonly property var heat: p.h

    // Fonts are bundled (see fonts/) and registered in main.cpp.
    readonly property string ui: "IBM Plex Sans Arabic"
    readonly property string serif: "Amiri"
    readonly property string quran: "Amiri Quran"
    readonly property string kufi: "Reem Kufi"
}
