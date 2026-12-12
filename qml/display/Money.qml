import QtQuick
import Finanzas

// Monto con cifras tabulares. Se actualiza al instante (sin conteo animado).
Text {
    property real value: 0
    property bool sign: false
    text: Backend.money(Math.round(value), sign)
    font.features: Theme.tnum
    color: Theme.text
}
