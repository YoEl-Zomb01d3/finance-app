import QtQuick
import QtQuick.Layouts
import Finanzas

// Bloque bento: color sólido, etiqueta mono arriba, contenido abajo.
// tone: nombre de Theme.tiles ("blue", "orange", …) o "" para superficie neutra.
Rectangle {
    id: root
    property string tone: ""
    property color fill: tone !== "" ? Theme.tiles[tone] : Theme.surface
    readonly property color fg: tone !== "" ? Theme.onColor(fill) : Theme.text
    readonly property color fgDim: tone !== "" ? Theme.onColorDim(fill) : Theme.textDim
    property string label: ""
    property alias labelItem: lbl
    property bool clickable: false
    default property alias content: body.data
    signal clicked()
    radius: Theme.r
    color: fill
    border.width: tone === "" ? 1 : 0
    border.color: clickable && ma.containsMouse ? Theme.borderStrong : Theme.border
    implicitHeight: lbl.implicitHeight + body.implicitHeight + 44

    MouseArea {
        id: ma
        anchors.fill: parent
        enabled: root.clickable
        hoverEnabled: root.clickable
        cursorShape: root.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
    Text {
        id: lbl
        visible: root.label !== ""
        anchors { left: parent.left; top: parent.top; right: parent.right; margins: 20 }
        text: root.label
        color: root.fgDim
        font.family: Theme.mono
        font.pixelSize: 11
        font.weight: Font.Medium
        font.letterSpacing: 1.4
        font.capitalization: Font.AllUppercase
        elide: Text.ElideRight
    }
    ColumnLayout {
        id: body
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 20 }
        spacing: 4
    }
    // Leve "presión" al hacer clic (hilo de render)
    scale: clickable && ma.pressed ? 0.985 : 1
    Behavior on scale { ScaleAnimator { duration: Theme.fast } }
}
