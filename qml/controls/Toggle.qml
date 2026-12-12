import QtQuick
import QtQuick.Controls.Basic
import Finanzas

// Interruptor on/off. La perilla se mueve en el hilo de render (XAnimator): fluido aunque la UI esté ocupada.
Switch {
    id: s
    padding: 0
    implicitWidth: 38
    implicitHeight: 22
    focusPolicy: Qt.TabFocus
    indicator: Rectangle {
        implicitWidth: 38; implicitHeight: 22; radius: 11
        color: s.checked ? Theme.primary : Theme.track
        border.width: s.visualFocus ? 2 : 0
        border.color: Theme.primary
        Behavior on color { ColorAnimation { duration: Theme.med } }
        Rectangle {
            width: 16; height: 16; radius: 8; y: 3
            x: s.checked ? parent.width - width - 3 : 3
            color: s.checked ? Theme.primaryInk : Theme.textDim
            Behavior on x { XAnimator { duration: Theme.med; easing.type: Theme.ease } }
        }
    }
    contentItem: Item {}
}
