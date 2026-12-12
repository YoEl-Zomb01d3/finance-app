import QtQuick
import QtQuick.Controls.Basic
import Finanzas

// Campo de texto con etiqueta opcional. money: alinea a la derecha con cifras tabulares.
Column {
    id: root
    property alias text: tf.text
    property alias placeholder: tf.placeholderText
    property alias field: tf
    property string label: ""
    property string prefix: ""
    property string iconName: ""
    property bool money: false
    signal accepted()
    signal edited()
    signal downPressed()
    signal escapePressed()
    property bool handleEscape: false
    spacing: 6

    Label { visible: root.label !== ""; text: root.label }
    TextField {
        id: tf
        width: root.width
        implicitHeight: 38
        color: Theme.text
        placeholderTextColor: Theme.textFaint
        selectionColor: Theme.primary
        selectedTextColor: Theme.primaryInk
        font.pixelSize: root.money ? 15 : 14
        font.features: Theme.tnum
        leftPadding: root.prefix !== "" || root.iconName !== "" ? 36 : 12
        rightPadding: 12
        horizontalAlignment: root.money ? TextInput.AlignRight : TextInput.AlignLeft
        onAccepted: root.accepted()
        onTextEdited: root.edited()
        Keys.onDownPressed: (e) => { root.downPressed(); e.accepted = false }
        Keys.onEscapePressed: (e) => { root.escapePressed(); e.accepted = root.handleEscape }
        background: Rectangle {
            radius: Theme.rSmall
            color: Theme.field
            border.width: 1
            border.color: tf.activeFocus ? Theme.primary : Theme.border
            Behavior on border.color { ColorAnimation { duration: Theme.fast } }
            Rectangle {   // anillo de foco suave
                anchors.fill: parent
                anchors.margins: -3
                radius: parent.radius + 3
                color: "transparent"
                border.width: 3
                border.color: Theme.primarySoft
                opacity: tf.activeFocus ? 1 : 0
                Behavior on opacity { OpacityAnimator { duration: Theme.med; easing.type: Theme.ease } }
            }
            Text {
                visible: root.prefix !== ""
                text: root.prefix
                color: Theme.textFaint
                font.pixelSize: 13
                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
            }
            Icon {
                visible: root.iconName !== ""
                name: root.iconName
                size: 16
                color: Theme.textFaint
                anchors { left: parent.left; leftMargin: 11; verticalCenter: parent.verticalCenter }
            }
        }
    }
}
