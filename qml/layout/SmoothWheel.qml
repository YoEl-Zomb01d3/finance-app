import QtQuick
import Finanzas

// Scroll suave con la rueda del mouse (Qt por defecto salta a golpes).
// Se pone ENCIMA del Flickable: solo atrapa la rueda; los clics pasan de largo.
// En touchpad se respeta el desplazamiento por píxel (ya es suave).
Item {
    id: root
    required property Flickable flickable
    anchors.fill: flickable
    property real dest: 0

    function clamp(v) {
        const f = flickable
        const max = Math.max(f.originY, f.originY + f.contentHeight - f.height)
        return Math.max(f.originY, Math.min(v, max))
    }

    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: (ev) => {
            const f = root.flickable
            if (ev.pixelDelta.y !== 0) {          // touchpad
                anim.stop()
                f.contentY = root.clamp(f.contentY - ev.pixelDelta.y)
                root.dest = f.contentY
            } else {                               // rueda: acumula y anima
                if (!anim.running) root.dest = f.contentY
                root.dest = root.clamp(root.dest - ev.angleDelta.y * 1.1)
                anim.to = root.dest
                anim.restart()
            }
            f.flick(0, 0)
            ev.accepted = true
        }
    }
    NumberAnimation {
        id: anim
        target: root.flickable
        property: "contentY"
        duration: 280
        easing.type: Easing.OutCubic
    }
}
