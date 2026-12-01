pragma Singleton
import QtQuick

// Palettes ported from design/ui.html. Inputs are bound from Main.qml.
QtObject {
    id: root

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
            light: merge(paper, { accent: "#5E3814", orn: "#8E2A18", h: ["#E4D2A4", "#B29064", "#93704A", "#745233", "#543417"] }),
            dark: merge(leather, { accent: "#D6A55C", orn: "#E28A6C", h: ["#3A2B19", "#6E5230", "#93703F", "#BC9150", "#EABF77"] }) },
        red: {
            label: "رَقّ أحمر",
            light: merge(paper, { accent: "#7E2418", orn: "#7A5008", h: ["#E4D2A4", "#C98B7A", "#B0604F", "#97402F", "#7E2418"] }),
            dark: merge(leather, { accent: "#E28A6C", orn: "#D6A55C", h: ["#3A2B19", "#824434", "#A55843", "#C9715A", "#F29E84"] }) },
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
    readonly property var p: paletteOf(style, dark)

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
