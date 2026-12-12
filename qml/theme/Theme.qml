pragma Singleton
import QtQuick
import Finanzas

// Tokens de diseño. Estilo "bento retro": bloques de color plano, números enormes,
// etiquetas mono en mayúsculas, papel crema (claro) o carbón (oscuro).
// Todo es color plano: lo más barato de dibujar para la GPU (sin sombras ni blur).
QtObject {
    readonly property bool dark: Backend.dark

    // ---------- Paleta de bloques (igual en ambos temas) ----------
    readonly property var tiles: ({
        blue: "#2F5BEA", orange: "#FF6B2C", red: "#E8452C", yellow: "#F4C531",
        sky: "#7CC4F2", lilac: "#C9B8F5", pink: "#FF5DA2", cream: "#EFE6D2",
        teal: "#22A699", ink: dark ? "#F2EEE6" : "#15120F"
    })
    // Orden para colorear series (categorías, leyendas)
    readonly property var series: ["#2F5BEA", "#FF6B2C", "#F4C531", "#C9B8F5", "#22A699", "#FF5DA2", "#7CC4F2", "#E8452C", "#A3927A", "#6B6458"]

    // Texto legible sobre un bloque de color (tinta oscura o crema según luminancia)
    function onColor(c) {
        const col = Qt.color(c)
        const l = 0.2126 * col.r + 0.7152 * col.g + 0.0722 * col.b
        return l > 0.55 ? "#15120F" : "#FFF8EC"
    }
    function onColorDim(c) {
        const on = Qt.color(onColor(c))
        return Qt.rgba(on.r, on.g, on.b, 0.68)
    }

    // ---------- Acento (selección, foco, progreso) ----------
    readonly property color primary: dark ? "#5B7FFF" : "#2F5BEA"
    readonly property color primaryHover: dark ? "#7393FF" : "#2449C9"
    readonly property color primarySoft: dark ? Qt.rgba(0.36, 0.5, 1, 0.16) : Qt.rgba(0.18, 0.36, 0.92, 0.12)
    readonly property color primaryInk: "#FFFFFF"
    // Botón principal / selección fuerte: tinta sobre papel, crema sobre carbón
    readonly property color ink: dark ? "#F2EEE6" : "#15120F"
    readonly property color inkHover: dark ? "#FFFFFF" : "#2B241D"
    readonly property color inkText: dark ? "#15120F" : "#F7F2E6"

    // ---------- Superficies ----------
    readonly property color bg: dark ? "#0C0C0B" : "#E7E0CE"
    readonly property color surface: dark ? "#181816" : "#F4EFE2"
    readonly property color elevated: dark ? "#21211E" : "#FBF8F0"
    readonly property color border: dark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0.12, 0.1, 0.08, 0.08)
    readonly property color borderStrong: dark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0.12, 0.1, 0.08, 0.22)
    readonly property color divider: dark ? Qt.rgba(1, 1, 1, 0.07) : Qt.rgba(0.12, 0.1, 0.08, 0.09)
    readonly property color hover: dark ? Qt.rgba(1, 1, 1, 0.06) : Qt.rgba(0.12, 0.1, 0.08, 0.06)
    readonly property color press: dark ? Qt.rgba(1, 1, 1, 0.11) : Qt.rgba(0.12, 0.1, 0.08, 0.11)
    readonly property color field: dark ? Qt.rgba(1, 1, 1, 0.05) : "#FBF8F0"
    readonly property color barIdle: dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0.12, 0.1, 0.08, 0.14)
    readonly property color barHover: dark ? Qt.rgba(1, 1, 1, 0.24) : Qt.rgba(0.12, 0.1, 0.08, 0.28)
    readonly property color track: dark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(0.12, 0.1, 0.08, 0.08)
    readonly property color scrim: dark ? Qt.rgba(0, 0, 0, 0.62) : Qt.rgba(0.08, 0.06, 0.04, 0.35)

    // ---------- Texto ----------
    readonly property color text: dark ? "#F2EEE6" : "#15120F"
    readonly property color textDim: dark ? Qt.rgba(0.95, 0.93, 0.9, 0.62) : Qt.rgba(0.08, 0.07, 0.06, 0.64)
    readonly property color textFaint: dark ? Qt.rgba(0.95, 0.93, 0.9, 0.38) : Qt.rgba(0.08, 0.07, 0.06, 0.42)

    // ---------- Estados ----------
    readonly property color good: primary
    readonly property color warn: dark ? "#F4C531" : "#A87A00"
    readonly property color bad: dark ? "#FF6A4D" : "#D13A1F"
    readonly property color badSoft: dark ? Qt.rgba(1, 0.42, 0.3, 0.15) : Qt.rgba(0.82, 0.23, 0.12, 0.11)

    // ---------- Tipografía ----------
    readonly property string mono: "Geist Mono"
    readonly property var tnum: ({ "tnum": 1 })

    // ---------- Responsivo ----------
    readonly property int narrow: 720
    readonly property int medium: 980
    readonly property int sidebarCollapse: 1120

    // ---------- Medidas ----------
    readonly property int r: 22         // bloques grandes
    readonly property int rSmall: 12    // campos y filas
    readonly property int gap: 14

    // ---------- Movimiento: respuesta inmediata ----------
    readonly property int fast: 80
    readonly property int med: 160
    readonly property int slow: 220
    readonly property int ease: Easing.OutCubic

    function toneColor(t) { return t === "over" ? bad : t === "tight" ? warn : text }
}
