import QtQuick
import QtQuick.Controls.Basic
import Finanzas

// Botón. variant: primary | soft | ghost | danger.
// confirm: true -> el primer clic pide "¿Seguro?" y recién el segundo emite activated().
Button {
    id: b
    property string variant: "primary"
    property string iconName: ""
    property bool compact: false
    property bool confirm: false
    property bool armed: false
    property string tip: ""          // texto de ayuda al pasar el mouse (útil en botones solo-ícono)
    signal activated()

    ToolTip {
        visible: b.tip !== "" && b.hovered && !b.down
        delay: 450
        text: b.tip
        y: b.height + 6
        padding: 7
        contentItem: Text { text: b.tip; color: Theme.inkText; font.pixelSize: 12; font.weight: Font.Medium }
        background: Rectangle { color: Theme.ink; radius: 8 }
        enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.fast } }
        exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }
    }

    readonly property bool iconOnly: text === "" && iconName !== ""
    readonly property color fg: !enabled ? Theme.textFaint
                              : variant === "primary" ? Theme.inkText
                              : variant === "danger" || armed ? Theme.bad
                              : variant === "soft" ? Theme.text
                              : Theme.textDim

    implicitHeight: compact ? 30 : 38
    implicitWidth: iconOnly ? implicitHeight : Math.max(implicitHeight, row.implicitWidth + (compact ? 26 : 36))
    font.pixelSize: compact ? 13 : 14
    font.weight: Font.Medium
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    padding: 0

    onClicked: {
        if (confirm && !armed) { armed = true; disarm.restart(); return }
        armed = false
        activated()
    }
    Timer { id: disarm; interval: 2800; onTriggered: b.armed = false }

    // Ícono y texto centrados dentro de la caja completa del botón (no en el área con padding).
    contentItem: Item {
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 7
            Icon {
                visible: b.iconName !== "" && !b.armed
                name: b.iconName
                color: b.fg
                size: b.compact ? 15 : 17
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                visible: b.text !== "" || b.armed
                text: b.armed ? "¿Seguro?" : b.text
                font: b.font
                color: b.fg
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }
    background: Rectangle {
        radius: height / 2
        color: b.variant === "primary" ? (b.down ? Qt.darker(Theme.ink, 1.1) : b.hovered ? Theme.inkHover : Theme.ink)
             : b.armed ? Theme.badSoft
             : b.variant === "soft" ? (b.down ? Theme.press : b.hovered ? Theme.press : Theme.hover)
             : b.variant === "danger" ? (b.hovered ? Theme.badSoft : "transparent")
             : (b.down ? Theme.press : b.hovered ? Theme.hover : "transparent")
        border.width: b.visualFocus ? 2 : 0
        border.color: Theme.primary
        opacity: b.enabled ? 1 : 0.5
        Behavior on color { ColorAnimation { duration: Theme.fast; easing.type: Theme.ease } }
    }
    scale: down ? 0.97 : 1
    Behavior on scale { ScaleAnimator { duration: Theme.fast } }
}
