import QtQuick
import QtQuick.Controls.Basic
import Finanzas

// Barra de scroll fina que aparece al moverse.
ScrollBar {
    id: sb
    policy: ScrollBar.AsNeeded
    minimumSize: 0.08
    contentItem: Rectangle {
        implicitWidth: 4
        radius: 2
        color: sb.pressed ? Theme.textDim : Theme.textFaint
        opacity: sb.active || sb.hovered ? 0.9 : 0
        Behavior on opacity { OpacityAnimator { duration: Theme.med; easing.type: Theme.ease } }
    }
    background: Item {}
}
