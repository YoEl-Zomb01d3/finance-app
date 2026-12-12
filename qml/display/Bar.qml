import QtQuick
import Finanzas

// Barra de progreso fina con ancho animado.
Rectangle {
    id: root
    property real value: 0
    property color fill: Theme.primary
    implicitHeight: 6
    radius: height / 2
    color: Theme.track
    Rectangle {
        height: parent.height
        radius: parent.radius
        width: root.value > 0 ? Math.max(parent.height, parent.width * Math.min(1, root.value)) : 0
        color: root.fill
        Behavior on width { NumberAnimation { duration: Theme.slow; easing.type: Theme.ease } }
        Behavior on color { ColorAnimation { duration: Theme.med } }
    }
}
