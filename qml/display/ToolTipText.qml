import QtQuick
import Finanzas

// Mini globo de ayuda (sin Popup: un simple rectángulo encima del padre). Costo ~0.
Rectangle {
    property alias text: t.text
    z: 100
    anchors.bottom: parent.top
    anchors.bottomMargin: 6
    anchors.horizontalCenter: parent.horizontalCenter
    width: t.implicitWidth + 14
    height: 24
    radius: 6
    color: Theme.ink
    Text { id: t; anchors.centerIn: parent; color: Theme.inkText; font.pixelSize: 11; font.weight: Font.Medium; font.features: Theme.tnum }
}
