import QtQuick
import Finanzas

// Selector de mes para formularios: ‹ Marzo 2027 ›
Column {
    id: root
    property string label: ""
    property int value: Backend.currentMonth
    property int minimum: 0
    spacing: 6
    Label { visible: root.label !== ""; text: root.label }
    Rectangle {
        width: root.width
        height: 38
        radius: Theme.rSmall
        color: Theme.field
        border.color: Theme.border
        Btn {
            variant: "ghost"; compact: true; iconName: "left"
            anchors { left: parent.left; leftMargin: 4; verticalCenter: parent.verticalCenter }
            enabled: !root.minimum || root.value > root.minimum
            onActivated: root.value--
        }
        Text {
            anchors.centerIn: parent
            text: Backend.monthName(root.value)
            color: Theme.text; font.pixelSize: 14; font.weight: Font.Medium
        }
        Btn {
            variant: "ghost"; compact: true; iconName: "right"
            anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
            onActivated: root.value++
        }
    }
}
