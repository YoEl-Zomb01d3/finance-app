import QtQuick
import QtQuick.Layouts
import Finanzas

ScrollPage {
    id: root
    required property var app
    readonly property var groups: [
        { t: "Ingresos fijos", type: 0 },
        { t: "Ingresos pasivos", type: 1 },
        { t: "Gastos fijos", type: 2 }
    ]

    readonly property bool wide: width >= Theme.medium

    PageHeader { title: "Planificar" }

    GridLayout {
        Layout.fillWidth: true
        columns: root.wide ? 2 : 1
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap

        // ---------- Fijos ----------
        Surface {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            Layout.preferredHeight: fixCol.implicitHeight + 36
            ColumnLayout {
                id: fixCol
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                spacing: 2
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.bottomMargin: 4
                    Heading { text: "Fijos"; Layout.fillWidth: true }
                    Btn { compact: true; variant: "soft"; iconName: "plus"; text: "Agregar"; onActivated: root.app.editRecurring(null) }
                }
                Text {
                    visible: Backend.recurrings.length === 0
                    Layout.leftMargin: 10
                    text: "Agrega tu sueldo y tus gastos de cada mes."
                    color: Theme.textFaint; font.pixelSize: 13
                }
                Repeater {
                    model: root.groups
                    delegate: ColumnLayout {
                        id: grp
                        required property var modelData
                        readonly property var items: Backend.recurrings.filter(r => r.type === modelData.type)
                        readonly property real total: items.filter(r => r.active && r.monthMask === 4095).reduce((a, r) => a + r.amount, 0)
                        visible: items.length > 0
                        Layout.fillWidth: true
                        Layout.topMargin: 8
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 10
                            Layout.rightMargin: 10
                            Layout.bottomMargin: 2
                            Text { text: grp.modelData.t; color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium; Layout.fillWidth: true }
                            Text { text: Backend.money(grp.total) + " / mes"; color: Theme.textFaint; font.pixelSize: 12; font.features: Theme.tnum }
                        }
                        Repeater {
                            model: grp.items
                            delegate: Row2 {
                                required property var modelData
                                clickable: true
                                opacity: modelData.active ? 1 : 0.45
                                title: modelData.name
                                subtitle: modelData.schedule + " · " + modelData.accountName
                                value: Backend.money(modelData.amount)
                                onClicked: root.app.editRecurring(modelData)
                            }
                        }
                    }
                }
            }
        }

        // ---------- Compras planificadas ----------
        Surface {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            Layout.preferredHeight: planCol.implicitHeight + 36
            ColumnLayout {
                id: planCol
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                spacing: 2
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.bottomMargin: 4
                    Heading { text: "Compras planificadas"; Layout.fillWidth: true }
                    Btn { compact: true; variant: "soft"; iconName: "plus"; text: "Planificar"; onActivated: root.app.editPlanned(null) }
                }
                Text {
                    visible: Backend.planned.length === 0
                    Layout.leftMargin: 10
                    text: "Nada planificado."
                    color: Theme.textFaint; font.pixelSize: 13
                }
                Repeater {
                    model: Backend.planned
                    delegate: Row2 {
                        required property var modelData
                        clickable: true
                        opacity: modelData.done ? 0.5 : 1
                        title: modelData.name
                        subtitle: (modelData.done ? "Comprado · " : "") + modelData.targetLabel + " · " + modelData.detail
                        value: Backend.money(modelData.amount)
                        onClicked: root.app.editPlanned(modelData)
                        Btn {
                            visible: !modelData.done
                            compact: true; variant: "ghost"; iconName: "check"
                            text: root.width >= 1100 || !root.wide ? "Marcar comprado" : ""
                            tip: "Marcar comprado"
                            onActivated: Backend.buyPlanned(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
