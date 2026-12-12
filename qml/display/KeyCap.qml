import QtQuick
import Finanzas

// Tecla dibujada: "Ctrl+K".
Rectangle {
    property alias text: kt.text
    implicitWidth: kt.implicitWidth + 12
    implicitHeight: 22
    radius: 6
    color: Theme.hover
    border.width: 1
    border.color: Theme.border
    Text { id: kt; anchors.centerIn: parent; color: Theme.text; font.pixelSize: 12; font.weight: Font.Medium }
}
