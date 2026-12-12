import QtQuick
import QtQuick.Layouts
import Finanzas

// Encabezado de página: título a la izquierda, acciones a la derecha. El título se recorta
// antes que las acciones cuando falta espacio.
RowLayout {
    id: root
    property string title: ""
    default property alias actions: actionsRow.data
    Layout.fillWidth: true
    spacing: 12
    Text {
        text: root.title
        color: Theme.text
        font.pixelSize: 30
        font.weight: Font.Bold
        font.letterSpacing: -0.8
        elide: Text.ElideRight
        Layout.fillWidth: true
        Layout.minimumWidth: 60
    }
    Row { id: actionsRow; spacing: 6; Layout.alignment: Qt.AlignVCenter }
}
