import QtQuick
import Finanzas

// Panel base: color plano + borde fino. Sin sombras ni blur (cuesta lo mismo que un rectángulo).
Rectangle {
    property bool elevatedSurface: false
    radius: Theme.r
    color: elevatedSurface ? Theme.elevated : Theme.surface
    border.color: Theme.border
    border.width: 1
}
