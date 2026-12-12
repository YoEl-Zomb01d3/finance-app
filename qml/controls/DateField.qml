import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

// Campo de fecha con calendario. value = días desde 1970 (como el núcleo C++).
Column {
    id: root
    property string label: ""
    property int value: Backend.today()
    property int viewYM: Backend.ymOf(value)
    spacing: 6

    Label { visible: root.label !== ""; text: root.label }
    Rectangle {
        id: box
        width: root.width
        height: 38
        radius: Theme.rSmall
        color: Theme.field
        border.color: pop.visible ? Theme.primary : Theme.border
        Behavior on border.color { ColorAnimation { duration: Theme.fast } }
        Icon { name: "calendar"; size: 16; color: Theme.textFaint; anchors { left: parent.left; leftMargin: 11; verticalCenter: parent.verticalCenter } }
        Text {
            anchors { left: parent.left; leftMargin: 36; verticalCenter: parent.verticalCenter }
            text: {
                const t = Backend.today()
                return root.value === t ? "Hoy" : root.value === t - 1 ? "Ayer" : Backend.prettyDate(root.value, true)
            }
            color: Theme.text; font.pixelSize: 14
        }
        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { root.viewYM = Backend.ymOf(root.value); pop.open() } }
    }

    Popup {
        id: pop
        y: box.height + 6
        width: 288
        padding: 12
        transformOrigin: Item.TopLeft
        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.med; easing.type: Theme.ease }
            NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.med; easing.type: Theme.ease }
        }
        exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }
        background: Surface { elevatedSurface: true; radius: 14 }

        contentItem: ColumnLayout {
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Btn { variant: "ghost"; compact: true; iconName: "left"; onActivated: root.viewYM-- }
                Text { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; text: Backend.monthName(root.viewYM); color: Theme.text; font.pixelSize: 14; font.weight: Font.DemiBold }
                Btn { variant: "ghost"; compact: true; iconName: "right"; onActivated: root.viewYM++ }
            }
            Grid {
                id: grid
                columns: 7
                Layout.fillWidth: true
                readonly property real cell: (pop.width - 24) / 7
                readonly property int first: Backend.dayOf(root.viewYM, 1)
                readonly property int lead: (Backend.weekday(first) + 6) % 7   // lunes = 0
                readonly property int count: Backend.daysIn(root.viewYM)
                Repeater {
                    model: ["L", "M", "M", "J", "V", "S", "D"]
                    delegate: Text {
                        required property string modelData
                        width: grid.cell; height: 26
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        text: modelData; color: Theme.textFaint; font.pixelSize: 11; font.weight: Font.Medium
                    }
                }
                Repeater {
                    model: 42
                    delegate: Item {
                        id: dc
                        required property int index
                        readonly property int dnum: index - grid.lead + 1
                        readonly property bool valid: dnum >= 1 && dnum <= grid.count
                        readonly property int day: grid.first + dnum - 1
                        readonly property bool sel: valid && day === root.value
                        readonly property bool isToday: valid && day === Backend.today()
                        width: grid.cell; height: 34
                        visible: index < Math.ceil((grid.lead + grid.count) / 7) * 7
                        Rectangle {
                            anchors.centerIn: parent
                            width: 32; height: 32; radius: 9
                            color: dc.sel ? Theme.primary : dma.containsMouse && dc.valid ? Theme.hover : "transparent"
                            border.width: dc.isToday && !dc.sel ? 1 : 0
                            border.color: Theme.primary
                            Behavior on color { ColorAnimation { duration: Theme.fast } }
                        }
                        Text {
                            anchors.centerIn: parent
                            visible: dc.valid
                            text: dc.dnum
                            color: dc.sel ? Theme.primaryInk : dc.day > Backend.today() ? Theme.textDim : Theme.text
                            font.pixelSize: 13; font.features: Theme.tnum
                        }
                        MouseArea {
                            id: dma
                            anchors.fill: parent
                            enabled: dc.valid
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: { root.value = dc.day; pop.close() }
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Btn { variant: "ghost"; compact: true; text: "Ayer"; onActivated: { root.value = Backend.today() - 1; pop.close() } }
                Item { Layout.fillWidth: true }
                Btn { variant: "soft"; compact: true; text: "Hoy"; onActivated: { root.value = Backend.today(); pop.close() } }
            }
        }
    }
}
