import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

ScrollPage {
    id: root
    required property var app
    readonly property var kindNames: ["Débito", "Efectivo", "Crédito", "CTS"]
    property bool showArchived: false
    readonly property bool tight: width < Theme.narrow

    PageHeader {
        title: "Cuentas"
        Btn { variant: "ghost"; iconName: "transfer"; text: root.tight ? "" : "Transferencia"; tip: "Transferencia (Ctrl+T)"; onActivated: root.app.newTxn(2) }
        Btn { variant: "soft"; iconName: "plus"; text: "Cuenta"; onActivated: root.app.editAccount(null) }
    }

    Surface {
        Layout.fillWidth: true
        Layout.preferredHeight: totals.implicitHeight + 40
        GridLayout {
            id: totals
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 }
            columns: root.tight ? 2 : 4
            columnSpacing: 0
            rowSpacing: 16
            Repeater {
                model: [
                    { t: "Disponible", v: Backend.totals.liquid },
                    { t: "CTS", v: Backend.totals.restricted },
                    { t: "Deuda", v: -Backend.totals.debt },
                    { t: "Patrimonio", v: Backend.totals.net }
                ]
                delegate: RowLayout {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 20
                    Rectangle { visible: index % totals.columns > 0; width: 1; Layout.fillHeight: true; color: Theme.divider }
                    Column {
                        Layout.fillWidth: true
                        spacing: 6
                        Heading { text: modelData.t }
                        BigMoney { value: modelData.v; size: 26 }
                    }
                }
            }
        }
    }

    Text {
        visible: Backend.totals.owedToMe > 0 || Backend.totals.iOwe > 0
        Layout.leftMargin: 4
        Layout.topMargin: -6
        text: "El patrimonio incluye préstamos: te deben " + Backend.money(Backend.totals.owedToMe) + " · debes " + Backend.money(Backend.totals.iOwe)
        color: Theme.textFaint; font.pixelSize: 12; font.features: Theme.tnum
        elide: Text.ElideRight
        Layout.fillWidth: true
    }

    GridLayout {
        Layout.fillWidth: true
        columns: Math.max(1, Math.floor((root.width + Theme.gap) / 300))
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap
        Repeater {
            model: Backend.accounts.filter(a => root.showArchived || !a.archived)
            // Cada cuenta es una tarjeta de su color (como una tarjeta física)
            delegate: Rectangle {
                id: card
                required property var modelData
                readonly property bool credit: modelData.kind === 2
                readonly property color fg: Theme.onColor(modelData.color)
                readonly property color fgDim: Theme.onColorDim(modelData.color)
                readonly property real shown: credit ? Math.max(0, -modelData.balance) : modelData.balance
                Layout.fillWidth: true
                Layout.preferredHeight: 178
                radius: Theme.r
                color: modelData.color
                opacity: modelData.archived ? 0.45 : 1
                scale: cma.pressed ? 0.985 : cma.containsMouse ? 1.01 : 1
                Behavior on scale { ScaleAnimator { duration: Theme.med; easing.type: Theme.ease } }
                MouseArea { id: cma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.app.editAccount(card.modelData) }

                // Círculos decorativos (como el logo de una tarjeta), planos y baratos
                Rectangle { x: parent.width - 74; y: 18; width: 26; height: 26; radius: 13; color: card.fg; opacity: 0.22 }
                Rectangle { x: parent.width - 58; y: 18; width: 26; height: 26; radius: 13; color: card.fg; opacity: 0.22 }

                ColumnLayout {
                    anchors { fill: parent; margins: 20 }
                    spacing: 2
                    Text { text: card.modelData.name; color: card.fg; font.pixelSize: 16; font.weight: Font.Bold; elide: Text.ElideRight; Layout.fillWidth: true; Layout.rightMargin: 70 }
                    Text {
                        text: root.kindNames[card.modelData.kind].toUpperCase() + (card.modelData.spendable === false && !card.credit ? " · RESERVADA" : "")
                        color: card.fgDim; font.family: Theme.mono; font.pixelSize: 10; font.letterSpacing: 1.3
                    }
                    Item { Layout.fillHeight: true }
                    Text { text: card.credit ? "DEUDA" : "SALDO"; color: card.fgDim; font.family: Theme.mono; font.pixelSize: 10; font.letterSpacing: 1.3 }
                    BigMoney { value: card.shown; size: 34; color: card.fg }
                    Rectangle {
                        visible: card.credit && card.modelData.limit > 0
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        implicitHeight: 6; radius: 3
                        color: Qt.rgba(card.fg.r, card.fg.g, card.fg.b, 0.2)
                        Rectangle {
                            height: 6; radius: 3; color: card.fg
                            width: parent.width * Math.min(1, card.modelData.limit > 0 ? Math.max(0, -card.modelData.balance) / card.modelData.limit : 0)
                        }
                    }
                    Text {
                        visible: card.credit && card.modelData.limit > 0
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: "Disponible " + Backend.money(card.modelData.limit + Math.min(0, card.modelData.balance)) + " de " + Backend.money(card.modelData.limit)
                        color: card.fgDim; font.pixelSize: 12; font.features: Theme.tnum
                    }
                }
            }
        }
    }

    Btn {
        visible: Backend.accounts.some(a => a.archived)
        variant: "ghost"; compact: true
        text: root.showArchived ? "Ocultar archivadas" : "Ver archivadas"
        onActivated: root.showArchived = !root.showArchived
    }
}
