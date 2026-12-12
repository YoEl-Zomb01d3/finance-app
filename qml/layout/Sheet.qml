import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

// Diálogo modal. Entra con escala + opacidad (curva suave), sale rápido.
Popup {
    id: root
    property string title: ""
    default property alias content: body.data
    property alias footer: foot.data
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(500, parent ? parent.width - 48 : 500)
    height: Math.min(implicitHeight, parent ? parent.height - 48 : 800)
    modal: true
    focus: true
    padding: 22
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Rectangle { color: Theme.scrim }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.med; easing.type: Theme.ease }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: Theme.med; easing.type: Theme.ease }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast + 20; easing.type: Easing.OutCubic }
        NumberAnimation { property: "scale"; to: 0.98; duration: Theme.fast + 20 }
    }
    background: Surface { elevatedSurface: true; radius: Theme.r }

    contentItem: ColumnLayout {
        spacing: 18
        RowLayout {
            Layout.fillWidth: true
            Text { text: root.title; color: Theme.text; font.pixelSize: 20; font.weight: Font.Bold; font.letterSpacing: -0.3; Layout.fillWidth: true; elide: Text.ElideRight }
            Btn { variant: "ghost"; compact: true; iconName: "x"; onActivated: root.close() }
        }
        Flickable {
            id: bf
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: body.implicitHeight
            contentHeight: body.implicitHeight
            clip: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            ColumnLayout { id: body; width: bf.width; spacing: 14 }
        }
        RowLayout { id: foot; Layout.fillWidth: true; Layout.topMargin: 4; spacing: 8 }
    }
}
