import QtQuick
import QtQuick.Layouts
import Finanzas

// Fila de lista: título, subtítulo opcional, valor a la derecha, hover animado y clic opcional.
Rectangle {
    id: root
    property string title: ""
    property string subtitle: ""
    property string value: ""
    property color valueColor: Theme.text
    property bool clickable: false
    property bool done: false
    default property alias trailing: extra.data
    signal clicked()
    Layout.fillWidth: true
    implicitHeight: subtitle !== "" ? 48 : 38
    radius: Theme.rSmall
    color: clickable && ma.containsMouse ? Theme.hover : "transparent"
    Behavior on color { ColorAnimation { duration: Theme.fast } }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: root.clickable
        enabled: root.clickable
        cursorShape: root.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
    RowLayout {
        anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
        spacing: 10
        Column {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 2
            Text { width: parent.width; text: root.title; color: Theme.text; font.pixelSize: 14; elide: Text.ElideRight }
            Text { width: parent.width; visible: root.subtitle !== ""; text: root.subtitle; color: Theme.textFaint; font.pixelSize: 12; elide: Text.ElideRight }
        }
        Row { id: extra; spacing: 4; Layout.alignment: Qt.AlignVCenter }
        Icon { visible: root.done; name: "check"; size: 14; color: Theme.textFaint }
        Text {
            visible: root.value !== ""
            text: root.value
            color: root.valueColor
            font.pixelSize: 14
            font.features: Theme.tnum
        }
    }
}
