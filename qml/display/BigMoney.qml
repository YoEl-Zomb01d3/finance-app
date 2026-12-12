import QtQuick
import Finanzas

// Monto grande: "S/" y céntimos más chicos, cifra principal enorme y compacta.
//   S/ 3,543.60  →  [S/] [3,543][.60]
Row {
    id: root
    property real value: 0
    property int size: 48
    property color color: Theme.text
    property bool showCents: true
    readonly property string full: Backend.money(Math.round(Math.abs(value)))   // "S/ 1,234.56"
    readonly property string whole: full.slice(3, full.length - 3)
    spacing: 0
    Text {
        text: (root.value < 0 ? "−" : "") + "S/ "
        color: root.color; opacity: 0.7
        font.pixelSize: Math.round(root.size * 0.42); font.weight: Font.Medium
        anchors.baseline: main.baseline
    }
    Text {
        id: main
        text: root.whole
        color: root.color
        font.pixelSize: root.size
        font.weight: Font.Bold
        font.letterSpacing: -root.size * 0.04
        font.features: Theme.tnum
    }
    Text {
        visible: root.showCents
        text: root.full.slice(-3)
        color: root.color; opacity: 0.7
        font.pixelSize: Math.round(root.size * 0.42); font.weight: Font.Medium
        font.features: Theme.tnum
        anchors.baseline: main.baseline
    }
}
