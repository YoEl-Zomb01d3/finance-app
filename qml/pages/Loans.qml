import QtQuick
import QtQuick.Layouts
import Finanzas

// Préstamos: quién me debe, a quién debo, cuánto falta y cuándo vence.
ScrollPage {
    id: root
    required property var app
    readonly property bool tight: width < Theme.narrow
    readonly property var t: Backend.loanTotals
    property int filter: 0          // 0 pendientes · 1 me deben · 2 debo · 3 saldados
    property string person: ""      // filtro por persona ("" = todas)
    readonly property var shown: Backend.loans.filter(l =>
        (person === "" || l.person === person) &&
        (filter === 0 ? !l.settled : filter === 1 ? !l.settled && l.lent : filter === 2 ? !l.settled && !l.lent : l.settled))

    PageHeader {
        title: "Préstamos"
        Btn { variant: "ghost"; iconName: "expense"; text: root.tight ? "" : "Me prestaron"; tip: "Alguien te prestó dinero"; onActivated: root.app.newLoan(false) }
        Btn { variant: "soft"; iconName: "plus"; text: root.tight ? "Presté" : "Presté dinero"; tip: "Nuevo préstamo (Ctrl+L)"; onActivated: root.app.newLoan(true) }
    }

    // ---------- Totales (bento) ----------
    GridLayout {
        Layout.fillWidth: true
        columns: root.tight ? 2 : 4
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap
        Tile {
            id: tOwed; tone: "sky"; label: "Te deben"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 128
            BigMoney { value: root.t.owedToMe; size: 28; color: tOwed.fg }
        }
        Tile {
            id: tOwe; tone: "lilac"; label: "Debes"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 128
            BigMoney { value: root.t.iOwe; size: 28; color: tOwe.fg }
        }
        Tile {
            label: "Balance"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 128
            BigMoney { value: root.t.net; size: 28; color: root.t.net < 0 ? Theme.bad : Theme.text }
        }
        Tile {
            id: tOver; tone: root.t.overdue > 0 ? "red" : ""; label: "Vencidos"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 128
            Text { text: root.t.overdue; color: tOver.fg; font.pixelSize: 40; font.weight: Font.Bold; font.letterSpacing: -1.5 }
        }
    }

    // ---------- Por persona ----------
    Flow {
        visible: Backend.people.length > 1
        Layout.fillWidth: true
        spacing: 6
        Repeater {
            model: Backend.people
            delegate: Rectangle {
                id: chip
                required property var modelData
                readonly property bool sel: root.person === modelData.person
                height: 32
                width: chipRow.implicitWidth + 22
                radius: 16
                color: sel ? Theme.ink : cma.containsMouse ? Theme.press : Theme.hover
                Behavior on color { ColorAnimation { duration: Theme.fast } }
                Row {
                    id: chipRow
                    anchors.centerIn: parent
                    spacing: 8
                    Text { text: chip.modelData.person; color: chip.sel ? Theme.inkText : Theme.text; font.pixelSize: 13; font.weight: Font.Medium; anchors.verticalCenter: parent.verticalCenter }
                    Text {
                        text: (chip.modelData.net >= 0 ? "te debe " : "le debes ") + Backend.money(Math.abs(chip.modelData.net))
                        color: chip.sel ? Theme.inkText : chip.modelData.overdue ? Theme.bad : Theme.textDim
                        font.pixelSize: 12; font.features: Theme.tnum
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                MouseArea { id: cma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.person = chip.sel ? "" : chip.modelData.person }
            }
        }
    }

    Segmented {
        Layout.preferredWidth: Math.min(460, root.width)
        options: ["Pendientes", "Me deben", "Debo", "Saldados"]
        current: root.filter
        onPicked: (i) => root.filter = i
    }

    // ---------- Lista ----------
    Surface {
        visible: root.shown.length === 0
        Layout.fillWidth: true
        Layout.preferredHeight: 150
        Column {
            anchors.centerIn: parent
            spacing: 12
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: Backend.loans.length === 0 ? "Aún no registras préstamos" : root.filter === 3 ? "Nada saldado todavía" : "Nada pendiente aquí"
                color: Theme.textFaint; font.pixelSize: 14
            }
            Btn {
                visible: Backend.loans.length === 0
                anchors.horizontalCenter: parent.horizontalCenter
                variant: "soft"; compact: true; iconName: "plus"; text: "Registrar un préstamo"
                onActivated: root.app.newLoan(true)
            }
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: Math.max(1, Math.floor((root.width + Theme.gap) / 320))
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap
        Repeater {
            model: root.shown
            delegate: Rectangle {
                id: card
                required property var modelData
                readonly property var l: modelData
                readonly property color tint: l.settled ? Theme.surface : l.overdue ? Theme.tiles.red : l.lent ? Theme.tiles.sky : Theme.tiles.lilac
                readonly property color fg: l.settled ? Theme.text : Theme.onColor(tint)
                readonly property color fgDim: l.settled ? card.fgDim : Theme.onColorDim(tint)
                radius: Theme.r
                color: tint
                border.width: l.settled ? 1 : 0
                border.color: Theme.border
                scale: lma.pressed ? 0.985 : lma.containsMouse ? 1.01 : 1
                Behavior on scale { ScaleAnimator { duration: Theme.med; easing.type: Theme.ease } }
                Layout.fillWidth: true
                Layout.preferredHeight: 170
                opacity: l.settled ? 0.7 : 1
                MouseArea { id: lma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.app.openLoan(card.l.id) }
                ColumnLayout {
                    anchors { fill: parent; margins: 18 }
                    spacing: 4
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Rectangle {
                            width: 26; height: 26; radius: 13
                            color: Qt.rgba(card.fg.r, card.fg.g, card.fg.b, 0.15)
                            Text { anchors.centerIn: parent; text: card.l.person.charAt(0).toUpperCase(); color: card.fg; font.pixelSize: 12; font.weight: Font.DemiBold }
                        }
                        Text { text: card.l.person; color: card.fg; font.pixelSize: 14; font.weight: Font.Medium; elide: Text.ElideRight; Layout.fillWidth: true }
                        Text {
                            text: card.l.lent ? "Le presté" : "Me prestó"
                            color: card.fgDim; font.pixelSize: 12
                        }
                    }
                    Item { Layout.fillHeight: true }
                    Text {
                        text: card.l.settled ? (card.l.closed ? "Cerrado" : "Saldado") : card.l.lent ? "Te debe" : "Le debes"
                        color: card.fgDim; font.pixelSize: 12
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        BigMoney { value: card.l.settled ? card.l.principal : card.l.pending; size: 30; color: card.fg }
                        Item { Layout.fillWidth: true }
                        Text {
                            visible: card.l.returned > 0 && !card.l.settled
                            text: "de " + Backend.money(card.l.principal)
                            color: card.fgDim; font.pixelSize: 12; font.features: Theme.tnum
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true; Layout.topMargin: 4
                        implicitHeight: 6; radius: 3
                        color: Qt.rgba(card.fg.r, card.fg.g, card.fg.b, 0.2)
                        Rectangle { height: 6; radius: 3; color: card.fg; width: parent.width * Math.min(1, card.l.progress) }
                    }
                    Text {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: card.l.dueText !== "" ? card.l.dueText : card.l.note !== "" ? card.l.note : "Desde el " + card.l.dateLabel
                        color: card.fgDim; font.weight: card.l.overdue || (card.l.dueText !== "" && card.l.daysToDue <= 3) ? Font.Bold : Font.Normal
                        font.pixelSize: 12
                    }
                }
            }
        }
    }
}
