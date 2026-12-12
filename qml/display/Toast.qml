import QtQuick
import QtQuick.Layouts
import Finanzas

// Aviso flotante abajo. Si es "deshacer", muestra el botón.
Surface {
    id: root
    elevatedSurface: true
    color: Theme.ink
    border.width: 0
    property string msg: ""
    property bool canUndo: false
    property bool shown: false
    width: content.implicitWidth + 32
    height: 44
    radius: height / 2
    anchors.horizontalCenter: parent.horizontalCenter
    y: parent.height - (shown ? height + 24 : 0)
    opacity: shown ? 1 : 0
    visible: shown || opacity > 0
    // Animators: corren en el hilo de render (no se traban si la UI está ocupada).
    Behavior on y { YAnimator { duration: Theme.slow; easing.type: Theme.ease } }
    Behavior on opacity { OpacityAnimator { duration: Theme.med; easing.type: Theme.ease } }

    RowLayout {
        id: content
        anchors.centerIn: parent
        spacing: 14
        Text { text: root.msg; color: Theme.inkText; font.pixelSize: 13; font.weight: Font.Medium }
        Btn {
            visible: root.canUndo
            compact: true; variant: "soft"; iconName: "undo"; text: "Deshacer"
            onActivated: { Backend.undo(); root.shown = false }
        }
    }
    Timer { id: t; interval: root.canUndo ? 5000 : 2600; onTriggered: root.shown = false }
    Connections {
        target: Backend
        function onToast(text) { root.msg = text; root.canUndo = false; root.shown = true; t.restart() }
        function onUndoable(text) { root.msg = text; root.canUndo = true; root.shown = true; t.restart() }
    }
}
