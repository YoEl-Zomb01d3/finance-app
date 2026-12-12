import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import Finanzas

// Página desplazable con scroll suave. Los hijos van en una columna.
Item {
    id: root
    default property alias content: col.data
    property alias spacing: col.spacing
    property alias flickable: f

    Flickable {
        id: f
        anchors.fill: parent
        contentHeight: col.implicitHeight + 24
        boundsBehavior: Flickable.StopAtBounds
        pixelAligned: true
        clip: true
        maximumFlickVelocity: 3200
        flickDeceleration: 2600
        ScrollBar.vertical: Scroll {}
        ColumnLayout {
            id: col
            width: f.width - 14
            spacing: Theme.gap
        }
    }
    SmoothWheel { flickable: f }
}
