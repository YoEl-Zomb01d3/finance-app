import QtQuick
import Finanzas

// Mes global: [Hoy] ‹ Diciembre 2026 ›   ·   compact: ‹ Dic 2026 ›
Row {
    id: root
    property bool compact: false
    spacing: 2
    Btn {
        variant: "ghost"; compact: true; text: "Hoy"
        anchors.verticalCenter: parent.verticalCenter
        readonly property bool want: Backend.month !== Backend.currentMonth
        opacity: want ? 1 : 0
        visible: want || opacity > 0
        Behavior on opacity { OpacityAnimator { duration: Theme.med; easing.type: Theme.ease } }
        onActivated: Backend.goToday()
    }
    Btn { variant: "ghost"; iconName: "left"; tip: "Mes anterior (Alt+←)"; onActivated: Backend.prevMonth() }
    Text {
        width: root.compact ? 86 : 150
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignHCenter
        text: root.compact ? Backend.monthName(Backend.month, true) + " " + Math.floor(Backend.month / 12) : Backend.monthLabel
        color: Theme.text; font.pixelSize: 14; font.weight: Font.DemiBold
        elide: Text.ElideRight
    }
    Btn { variant: "ghost"; iconName: "right"; tip: "Mes siguiente (Alt+→)"; onActivated: Backend.nextMonth() }
}
