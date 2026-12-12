import QtQuick
import QtQuick.Layouts
import Finanzas

// Resumen en bloques (bento): lo importante en grande y en color; el detalle debajo.
ScrollPage {
    id: root
    required property var app
    readonly property var s: Backend.summary
    readonly property var incomes: Backend.lines.filter(l => l.type <= 1)
    readonly property var outs: Backend.lines.filter(l => l.type > 1)
    readonly property bool over: s.status === "over"
    readonly property bool wide: width >= Theme.medium
    readonly property bool tight: width < Theme.narrow
    readonly property string heroTone: over ? "red" : s.status === "tight" ? "yellow" : "blue"

    PageHeader {
        title: "Resumen"
        MonthBar { compact: root.tight }
    }

    // ---------- Bento principal ----------
    GridLayout {
        Layout.fillWidth: true
        columns: root.wide ? 4 : 2
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap

        // Cuánto puedo gastar: el bloque más grande, color según estado
        Tile {
            id: hero
            tone: root.heroTone
            label: root.over ? "Te pasaste por" : root.s.isPast ? "Te sobró" : "Puedes gastar"
            Layout.columnSpan: 2
            Layout.rowSpan: root.wide ? 2 : 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 2
            Layout.minimumHeight: root.tight ? 190 : 230
            BigMoney {
                value: root.s.remaining
                size: root.tight ? 46 : root.width > 1300 ? 76 : 62
                color: hero.fg
            }
            Text {
                visible: root.s.daysLeft > 0 && root.s.remaining > 0
                text: "≈ " + Backend.money(root.s.perDay) + " por día · quedan " + root.s.daysLeft + (root.s.daysLeft === 1 ? " día" : " días")
                color: hero.fg; font.pixelSize: 15; font.weight: Font.Medium; font.features: Theme.tnum
            }
            // Barra de uso del libre del mes
            Item { Layout.fillWidth: true; Layout.preferredHeight: 14 }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 10
                radius: 5
                color: Qt.rgba(hero.fg.r, hero.fg.g, hero.fg.b, 0.18)
                Rectangle {
                    height: parent.height; radius: 5
                    width: root.s.spentRatio > 0 ? Math.max(10, parent.width * Math.min(1, root.s.spentRatio)) : 0
                    color: hero.fg
                    Behavior on width { NumberAnimation { duration: Theme.slow; easing.type: Theme.ease } }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: Math.round(root.s.spentRatio * 100) + "% USADO"
                    color: hero.fgDim; font.family: Theme.mono; font.pixelSize: 11; font.letterSpacing: 1.2
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: "LIBRE " + Backend.money(root.s.free)
                    color: hero.fgDim; font.family: Theme.mono; font.pixelSize: 11; font.letterSpacing: 1.2; font.features: Theme.tnum
                }
            }
        }

        Tile {
            tone: "sky"; label: "Ingresos"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 140
            BigMoney { value: root.s.income; size: 30; color: parent.parent.fg }
        }
        Tile {
            tone: "lilac"; label: "Compromisos"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 140
            BigMoney { value: root.s.commitments; size: 30; color: parent.parent.fg }
        }
        Tile {
            id: spentTile
            tone: "orange"; label: "Ya gastaste"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 140
            BigMoney { value: root.s.spent; size: 30; color: spentTile.fg }
        }
        Tile {
            id: paceTile
            label: "A este ritmo"
            Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.preferredHeight: 140
            readonly property bool ok: root.s.paceValid && !root.s.isPast
            BigMoney {
                visible: paceTile.ok
                value: root.s.paceEnd
                size: 30
                color: root.s.paceEnd < 0 ? Theme.bad : Theme.text
            }
            Text {
                text: !paceTile.ok ? "Se calcula desde el día 3 del mes" : root.s.paceEnd >= 0 ? "te sobrarían a fin de mes" : "te faltarían a fin de mes"
                color: Theme.textDim; font.pixelSize: 13
                wrapMode: Text.WordWrap; Layout.fillWidth: true
            }
        }
    }

    // ---------- Gasto diario + por categoría ----------
    GridLayout {
        Layout.fillWidth: true
        columns: root.wide ? 2 : 1
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap

        // Mapa de puntos: un cuadrito por día, más intenso cuanto más gastaste
        Tile {
            id: heat
            label: "Gasto diario"
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            readonly property var days: root.s.daily || []
            readonly property real maxDay: Math.max(1, ...heat.days)
            readonly property real cell: Math.max(22, Math.min(34, (width * 0.58 - 40 - 6 * 6) / 7))
            // Días transcurridos del mes visible (todo el mes si ya pasó)
            readonly property int elapsed: root.s.todayIndex < 0 ? 0 : Math.min(days.length, root.s.todayIndex + 1)
            readonly property real sum: days.reduce((a, v) => a + v, 0)
            readonly property real avg: elapsed > 0 ? Math.round(sum / elapsed) : 0
            readonly property int maxIdx: maxDay > 1 ? days.indexOf(Math.max(...days)) : -1
            readonly property int zeroDays: days.slice(0, elapsed).filter(v => v === 0).length
            Layout.preferredHeight: 44 + 20 + 18 + Math.ceil((days.length + (root.s.firstWeekday + 6) % 7) / 7) * (cell + 6) + 4
            RowLayout {
                Layout.fillWidth: true
                spacing: 24
                ColumnLayout {
                    spacing: 6
                    Layout.alignment: Qt.AlignBottom
                    Row {
                        spacing: 6
                        Repeater {
                            model: ["L", "M", "M", "J", "V", "S", "D"]
                            delegate: Text {
                                required property string modelData
                                width: heat.cell; horizontalAlignment: Text.AlignHCenter
                                text: modelData; color: Theme.textFaint; font.family: Theme.mono; font.pixelSize: 10
                            }
                        }
                    }
                    Grid {
                        columns: 7
                        spacing: 6
                        Repeater {
                            model: (root.s.firstWeekday + 6) % 7      // huecos hasta el lunes
                            delegate: Item { width: heat.cell; height: heat.cell }
                        }
                        Repeater {
                            model: heat.days.length
                            delegate: Rectangle {
                                id: dc
                                required property int index
                                readonly property real v: heat.days[index]
                                readonly property bool future: index > root.s.todayIndex
                                width: heat.cell; height: heat.cell
                                radius: 7
                                color: v > 0 ? Qt.rgba(1, 0.42, 0.17, 0.22 + 0.78 * Math.sqrt(v / heat.maxDay)) : future ? "transparent" : Theme.track
                                border.width: index === root.s.todayIndex ? 2 : future ? 1 : 0
                                border.color: index === root.s.todayIndex ? Theme.text : Theme.track
                                Text {
                                    anchors.centerIn: parent
                                    text: dc.index + 1
                                    color: dc.v / heat.maxDay > 0.45 ? "#15120F" : Theme.textFaint
                                    font.family: Theme.mono; font.pixelSize: 10
                                }
                                MouseArea { id: dma; anchors.fill: parent; hoverEnabled: true }
                                ToolTipText { visible: dma.containsMouse && dc.v > 0; text: (dc.index + 1) + " · " + Backend.money(dc.v) }
                            }
                        }
                    }
                }
                // Estadísticas del mes
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignBottom
                    spacing: 14
                    Repeater {
                        model: [
                            { k: "Promedio por día", v: Backend.money(heat.avg) },
                            { k: "Día más caro", v: heat.maxIdx >= 0 ? "Día " + (heat.maxIdx + 1) + " · " + Backend.money(heat.maxDay) : "—" },
                            { k: "Días sin gastar", v: heat.zeroDays + " de " + heat.elapsed, big: true }
                        ]
                        delegate: ColumnLayout {
                            required property var modelData
                            spacing: 2
                            Heading { text: modelData.k }
                            Text {
                                text: modelData.v
                                color: modelData.big ? Theme.tiles.teal : Theme.text
                                font.pixelSize: modelData.big ? 30 : 20
                                font.weight: Font.Bold; font.letterSpacing: -0.5; font.features: Theme.tnum
                            }
                        }
                    }
                }
            }
        }

        // Por categoría: barra segmentada + leyenda + topes
        Tile {
            id: catTile
            label: "Gastos por categoría"
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: root.wide
            Layout.alignment: Qt.AlignTop
            readonly property var items: Backend.categorySpend
            readonly property real total: items.reduce((a, c) => a + c.spent, 0)
            Layout.preferredHeight: Math.max(root.wide ? heat.Layout.preferredHeight : 0, catCol.implicitHeight + 64)
            ColumnLayout {
                id: catCol
                Layout.fillWidth: true
                spacing: 12
                Text {
                    visible: catTile.items.length === 0
                    text: "Aún no hay gastos este mes."
                    color: Theme.textDim; font.pixelSize: 13
                }
                BigMoney { visible: catTile.total > 0; value: catTile.total; size: 30 }
                // Barra apilada
                Row {
                    visible: catTile.total > 0
                    Layout.fillWidth: true
                    height: 14
                    spacing: 3
                    Repeater {
                        model: catTile.items
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            height: 14
                            radius: 4
                            width: Math.max(4, (catTile.width - 40 - 3 * (catTile.items.length - 1)) * modelData.spent / Math.max(1, catTile.total))
                            color: Theme.series[index % Theme.series.length]
                        }
                    }
                }
                // Leyenda con monto y tope
                GridLayout {
                    Layout.fillWidth: true
                    columns: catTile.width > 520 ? 2 : 1
                    columnSpacing: 20
                    rowSpacing: 8
                    Repeater {
                        model: catTile.items
                        delegate: RowLayout {
                            id: cc
                            required property var modelData
                            required property int index
                            readonly property bool over: modelData.budget > 0 && modelData.ratio > 1
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            spacing: 8
                            Rectangle { width: 10; height: 10; radius: 3; color: Theme.series[cc.index % Theme.series.length] }
                            Text { text: cc.modelData.name; color: Theme.text; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text {
                                text: Math.round(cc.modelData.spent * 100 / Math.max(1, catTile.total)) + "%"
                                color: Theme.textFaint; font.family: Theme.mono; font.pixelSize: 11
                            }
                            Text {
                                text: Backend.money(cc.modelData.spent).replace("S/ ", "") + (cc.modelData.budget > 0 ? " / " + Backend.money(cc.modelData.budget).replace("S/ ", "") : "")
                                color: cc.over ? Theme.bad : Theme.textDim
                                font.pixelSize: 12; font.features: Theme.tnum
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- Detalle + lateral ----------
    GridLayout {
        Layout.fillWidth: true
        columns: root.wide ? 2 : 1
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap

        Surface {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            Layout.preferredHeight: detail.implicitHeight + 36
            ColumnLayout {
                id: detail
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                spacing: 2
                Heading { text: "Detalle del mes"; Layout.leftMargin: 10; Layout.bottomMargin: 6 }
                Text {
                    visible: Backend.lines.length === 0
                    Layout.leftMargin: 10
                    text: "Sin ingresos ni gastos fijos todavía."
                    color: Theme.textFaint; font.pixelSize: 13
                }
                Text { visible: root.incomes.length > 0; text: "Ingresos"; color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium; Layout.leftMargin: 10; Layout.topMargin: 4 }
                Repeater {
                    model: root.incomes
                    delegate: Row2 {
                        required property var modelData
                        title: modelData.name
                        subtitle: modelData.date
                        value: "+" + Backend.money(modelData.amount)
                        done: modelData.done
                    }
                }
                Text { visible: root.outs.length > 0; text: "Compromisos"; color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium; Layout.leftMargin: 10; Layout.topMargin: 10 }
                Repeater {
                    model: root.outs
                    delegate: Row2 {
                        required property var modelData
                        title: modelData.name
                        subtitle: modelData.date
                        value: "−" + Backend.money(modelData.amount)
                        done: modelData.done
                    }
                }
                Rectangle { visible: Backend.lines.length > 0; Layout.fillWidth: true; Layout.topMargin: 6; height: 1; color: Theme.divider }
                Row2 {
                    visible: Backend.lines.length > 0
                    title: "Libre para el día a día"
                    value: Backend.money(root.s.free)
                }
            }
        }

        ColumnLayout {
            visible: Backend.pending.length > 0 || Backend.cards.length > 0 || Backend.loanTotals.open > 0
            Layout.fillWidth: !root.wide
            Layout.preferredWidth: root.wide ? 330 : -1
            Layout.maximumWidth: root.wide ? 330 : 100000
            Layout.alignment: Qt.AlignTop
            spacing: Theme.gap

            Surface {
                visible: Backend.pending.length > 0
                Layout.fillWidth: true
                Layout.preferredHeight: pend.implicitHeight + 36
                ColumnLayout {
                    id: pend
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                    spacing: 2
                    Heading { text: "Por registrar"; Layout.leftMargin: 10; Layout.bottomMargin: 6 }
                    Repeater {
                        model: Backend.pending
                        delegate: Row2 {
                            required property var modelData
                            title: modelData.name
                            subtitle: (modelData.income ? "+" : "−") + Backend.money(modelData.amount) + " · " + modelData.date
                            Btn {
                                compact: true; variant: "soft"
                                text: modelData.kind === "planned" ? "Comprado" : "Registrar"
                                onActivated: modelData.kind === "planned" ? Backend.buyPlanned(modelData.id) : Backend.registerRecurring(modelData.id, "")
                            }
                        }
                    }
                }
            }

            Repeater {
                model: Backend.cards
                delegate: Surface {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredHeight: cardCol.implicitHeight + 36
                    ColumnLayout {
                        id: cardCol
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            Icon { name: "card"; color: Theme.textDim; size: 16 }
                            Heading { text: modelData.name; Layout.fillWidth: true; elide: Text.ElideRight }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Column {
                                Layout.fillWidth: true
                                spacing: 2
                                Text { text: "Próximo pago"; color: Theme.textDim; font.pixelSize: 12 }
                                Money {
                                    value: modelData.statement
                                    font.pixelSize: 18; font.weight: Font.Medium
                                    color: modelData.statement > 0 && modelData.dueInDays <= 5 ? Theme.warn : Theme.text
                                }
                                Text { visible: modelData.nextDue !== ""; text: modelData.nextDue + (modelData.dueInDays >= 0 ? " · en " + modelData.dueInDays + " días" : ""); color: Theme.textFaint; font.pixelSize: 12 }
                            }
                            Column {
                                spacing: 2
                                Text { anchors.right: parent.right; text: "Deuda total"; color: Theme.textDim; font.pixelSize: 12 }
                                Money { anchors.right: parent.right; value: modelData.debt; font.pixelSize: 18; font.weight: Font.Medium }
                                Text { anchors.right: parent.right; visible: modelData.limit > 0; text: Math.round(modelData.usage * 100) + "% de la línea"; color: Theme.textFaint; font.pixelSize: 12 }
                            }
                        }
                        Bar { Layout.fillWidth: true; visible: modelData.limit > 0; value: modelData.usage; fill: modelData.usage > 0.7 ? Theme.warn : Theme.primary }
                        Text {
                            visible: modelData.nextClose !== ""
                            Layout.fillWidth: true
                            text: "Este ciclo llevas " + Backend.money(modelData.cycleSpent) + " · cierra " + modelData.nextClose
                            color: Theme.textFaint; font.pixelSize: 12; font.features: Theme.tnum
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            // Préstamos: lo pendiente y lo que vence pronto
            Surface {
                visible: Backend.loanTotals.open > 0
                Layout.fillWidth: true
                Layout.preferredHeight: loanCol.implicitHeight + 36
                ColumnLayout {
                    id: loanCol
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 18 }
                    spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Icon { name: "users"; color: Theme.textDim; size: 16 }
                        Heading { text: "Préstamos"; Layout.fillWidth: true }
                        Btn { compact: true; variant: "ghost"; iconName: "right"; tip: "Ver préstamos (Ctrl+6)"; onActivated: root.app.page = 4 }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Column {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Te deben"; color: Theme.textDim; font.pixelSize: 12 }
                            Money { value: Backend.loanTotals.owedToMe; font.pixelSize: 18; font.weight: Font.Medium }
                        }
                        Column {
                            spacing: 2
                            Text { anchors.right: parent.right; text: "Debes"; color: Theme.textDim; font.pixelSize: 12 }
                            Money { anchors.right: parent.right; value: Backend.loanTotals.iOwe; font.pixelSize: 18; font.weight: Font.Medium }
                        }
                    }
                    Repeater {
                        model: Backend.loans.filter(l => !l.settled && (l.overdue || (l.dueText !== "" && l.daysToDue <= 7))).slice(0, 3)
                        delegate: Row2 {
                            required property var modelData
                            clickable: true
                            title: (modelData.lent ? "" : "Pagar a ") + modelData.person
                            subtitle: modelData.dueText
                            value: Backend.money(modelData.pending)
                            valueColor: modelData.overdue ? Theme.bad : Theme.text
                            onClicked: root.app.openLoan(modelData.id)
                        }
                    }
                }
            }
        }
    }

    // ---------- Libre por mes (12 meses): barras píldora; el mes elegido en tinta ----------
    Tile {
        label: "Libre por mes · próximos 12"
        Layout.fillWidth: true
        Layout.preferredHeight: 270
        Item {
            id: chart
            Layout.fillWidth: true
            Layout.preferredHeight: 190
            readonly property real labelH: 22
            readonly property real valueH: 18
            readonly property bool anyNeg: Backend.projection.some(p => p.free < 0)
            readonly property bool anyPos: Backend.projection.some(p => p.free > 0)
            readonly property real plotH: Math.max(0, height - labelH - valueH)
            readonly property real zero: valueH + (anyNeg ? (anyPos ? plotH * 0.72 : 0) : plotH)
            readonly property real upH: zero - valueH
            readonly property real downH: valueH + plotH - zero

            Rectangle { visible: chart.anyNeg; x: 0; y: chart.zero; width: chart.width; height: 1; color: Theme.divider }
            Repeater {
                model: Backend.projection
                delegate: Item {
                    id: cell
                    required property var modelData
                    required property int index
                    readonly property bool neg: modelData.free < 0
                    readonly property real barH: Math.max(cw, Math.abs(modelData.ratio) * (neg ? chart.downH - 2 : chart.upH))
                    readonly property real cw: Math.min(34, cell.width - 14)
                    x: index * chart.width / 12
                    width: chart.width / 12
                    height: chart.height

                    Rectangle {
                        id: bar
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: cell.cw
                        radius: width / 2
                        height: cell.barH
                        Behavior on height { NumberAnimation { duration: Theme.slow; easing.type: Theme.ease } }
                        y: cell.neg ? chart.zero + 1 : chart.zero - height
                        color: cell.neg ? Theme.bad
                             : cell.modelData.selected ? Theme.ink
                             : cma.containsMouse ? Theme.barHover : Theme.barIdle
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: cell.neg ? bar.y + bar.height + 2 : bar.y - chart.valueH
                        visible: cell.width >= 44 || cell.modelData.selected || cma.containsMouse
                        text: Backend.money(cell.modelData.free).replace(/\.\d\d$/, "").replace("S/ ", "")
                        color: cell.neg ? Theme.bad : cell.modelData.selected || cma.containsMouse ? Theme.text : Theme.textFaint
                        font.family: Theme.mono; font.pixelSize: 10; font.features: Theme.tnum
                    }
                    Text {
                        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom }
                        text: cell.modelData.label.toUpperCase()
                        color: cell.modelData.selected ? Theme.text : Theme.textFaint
                        font.family: Theme.mono; font.pixelSize: 10; font.letterSpacing: 1
                        font.weight: cell.modelData.selected ? Font.Bold : Font.Normal
                    }
                    MouseArea { id: cma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: Backend.month = cell.modelData.ym }
                }
            }
        }
    }
}
