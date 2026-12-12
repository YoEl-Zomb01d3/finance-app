import QtQuick
import QtQuick.Layouts
import Finanzas

// Préstamo: nuevo (quién, cuánto, desde qué cuenta, cuándo pagan) o detalle
// (cuánto falta, registrar pago, prestar más, historial, cerrar).
Sheet {
    id: d
    property var lid: 0
    property bool lent: true
    property bool hasDue: false
    property bool moveRepay: true
    readonly property var loan: lid ? Backend.loans.find(l => l.id === lid) || null : null
    readonly property var history: { Backend.loans; return lid ? Backend.loanHistory(lid) : [] }
    readonly property var accs: Backend.accounts.filter(a => !a.archived)
    readonly property bool isNew: lid === 0
    readonly property var knownPeople: [...new Set(Backend.loans.map(l => l.person))]
    title: isNew ? "Nuevo préstamo" : loan ? loan.person : "Préstamo"
    width: Math.min(540, parent ? parent.width - 32 : 540)

    function openNew(lentDir) {
        lid = 0; lent = lentDir === undefined ? true : lentDir; hasDue = false
        person.text = ""; amount.text = ""; note.text = ""
        date.value = Backend.today(); due.value = Backend.today() + 30
        acc.currentId = 0
        open()
        person.field.forceActiveFocus()
    }
    function openLoan(id) {
        lid = id
        const l = loan
        if (!l) return
        lent = l.lent; hasDue = l.due !== ""
        person.text = l.person; note.text = l.note
        date.value = Backend.parseDate(l.date)
        due.value = l.due !== "" ? Backend.parseDate(l.due) : Backend.today() + 30
        moveRepay = true; moveAmount.text = ""; moveDate.value = Backend.today()
        const h = history.filter(x => x.accountId)       // última cuenta usada en este préstamo
        if (h.length) moveAcc.currentId = h[h.length - 1].accountId
        open()
        if (!l.settled) moveAmount.field.forceActiveFocus()
    }
    function saveData() {
        const ok = Backend.saveLoan({ id: lid, person: person.text, lent: lent, amount: amount.text,
                                      account: acc.currentId, date: Backend.dateText(date.value),
                                      due: hasDue ? Backend.dateText(due.value) : "", note: note.text })
        if (ok && isNew) close()
        return ok
    }
    function addMove() {
        if (Backend.loanMove({ loan: lid, repay: moveRepay, amount: moveAmount.text, account: moveAcc.currentId,
                               date: Backend.dateText(moveDate.value) }))
            moveAmount.text = ""
    }

    // ===================== Nuevo =====================
    Segmented {
        visible: d.isNew
        Layout.fillWidth: true
        options: ["Yo presté", "Me prestaron"]
        current: d.lent ? 0 : 1
        onPicked: (i) => d.lent = i === 0
    }
    Field {
        id: person
        visible: d.isNew
        Layout.fillWidth: true
        label: d.lent ? "¿A quién?" : "¿Quién te prestó?"
        placeholder: "Nombre"
        onAccepted: amount.field.forceActiveFocus()
    }
    Flow {   // personas con las que ya tienes préstamos: un clic y listo
        visible: d.isNew && d.knownPeople.length > 0 && person.text === ""
        Layout.fillWidth: true
        Layout.topMargin: -6
        spacing: 6
        Repeater {
            model: d.knownPeople.slice(0, 8)
            delegate: Btn { required property string modelData; compact: true; variant: "soft"; text: modelData; onActivated: { person.text = modelData; amount.field.forceActiveFocus() } }
        }
    }
    RowLayout {
        visible: d.isNew
        Layout.fillWidth: true
        spacing: 12
        Field { id: amount; Layout.fillWidth: true; Layout.preferredWidth: 1; label: "Monto"; money: true; prefix: "S/"; placeholder: "0.00"; onAccepted: d.saveData() }
        Combo {
            id: acc
            Layout.fillWidth: true; Layout.preferredWidth: 1
            label: d.lent ? "Salió de" : "Entró a"
            model: [{ id: 0, name: "Ninguna (ya estaba hecho)" }].concat(d.accs)
        }
    }

    // ===================== Detalle =====================
    ColumnLayout {
        visible: !d.isNew && d.loan !== null
        Layout.fillWidth: true
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            Column {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: !d.loan ? "" : d.loan.settled ? (d.loan.closed ? "Cerrado" : "Saldado") : d.loan.lent ? "Te debe" : "Le debes"
                    color: Theme.textDim; font.pixelSize: 13
                }
                BigMoney {
                    value: d.loan ? (d.loan.settled ? d.loan.principal : d.loan.pending) : 0
                    size: 38
                    color: d.loan && d.loan.overdue ? Theme.bad : d.loan && d.loan.settled ? Theme.textDim : Theme.text
                }
            }
            Column {
                spacing: 2
                Text { anchors.right: parent.right; text: d.loan ? "Prestado " + Backend.money(d.loan.principal) : ""; color: Theme.textDim; font.pixelSize: 12; font.features: Theme.tnum }
                Text { anchors.right: parent.right; text: d.loan ? "Devuelto " + Backend.money(d.loan.returned) : ""; color: Theme.textDim; font.pixelSize: 12; font.features: Theme.tnum }
                Text {
                    anchors.right: parent.right
                    visible: d.loan !== null && d.loan.dueText !== ""
                    text: d.loan ? d.loan.dueText : ""
                    color: d.loan && d.loan.overdue ? Theme.bad : d.loan && d.loan.daysToDue <= 3 ? Theme.warn : Theme.textFaint
                    font.pixelSize: 12
                }
            }
        }
        Bar { Layout.fillWidth: true; value: d.loan ? d.loan.progress : 0; fill: d.loan && d.loan.settled ? Theme.primary : Theme.textDim }
    }

    // Registrar pago / prestar más
    Surface {
        visible: !d.isNew && d.loan !== null && !d.loan.closed
        Layout.fillWidth: true
        Layout.preferredHeight: mv.implicitHeight + 28
        color: Theme.hover
        border.width: 0
        ColumnLayout {
            id: mv
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
            spacing: 12
            Segmented {
                Layout.fillWidth: true
                options: d.lent ? ["Me devolvió", "Le presté más"] : ["Le devolví", "Me prestó más"]
                current: d.moveRepay ? 0 : 1
                onPicked: (i) => d.moveRepay = i === 0
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Field {
                    id: moveAmount
                    Layout.fillWidth: true; Layout.preferredWidth: 1
                    money: true; prefix: "S/"
                    placeholder: d.moveRepay && d.loan && d.loan.pending > 0 ? Backend.money(d.loan.pending).replace("S/ ", "") : "0.00"
                    onAccepted: d.addMove()
                }
                Combo { id: moveAcc; Layout.fillWidth: true; Layout.preferredWidth: 1; model: d.accs }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                DateField { id: moveDate; Layout.preferredWidth: 170 }
                Btn {
                    visible: d.moveRepay && d.loan !== null && d.loan.pending > 0
                    variant: "ghost"; compact: true; text: "Todo"
                    tip: "Usar el monto pendiente completo"
                    onActivated: moveAmount.text = Backend.money(d.loan.pending).replace("S/ ", "").replace(/,/g, "")
                }
                Item { Layout.fillWidth: true }
                Btn { variant: "soft"; iconName: "check"; text: "Registrar"; enabled: moveAmount.text.trim() !== ""; onActivated: d.addMove() }
            }
        }
    }

    // Historial
    ColumnLayout {
        visible: !d.isNew && d.history.length > 0
        Layout.fillWidth: true
        spacing: 0
        Label { text: "Historial"; Layout.bottomMargin: 4 }
        Repeater {
            model: d.history
            delegate: Row2 {
                required property var modelData
                title: modelData.repay ? (d.lent ? "Te devolvió" : "Le devolviste") : (d.lent ? "Le prestaste" : "Te prestó")
                subtitle: modelData.date + " · " + modelData.account
                value: (modelData.repay === d.lent ? "+" : "−") + Backend.money(modelData.amount)
                valueColor: modelData.repay ? Theme.text : Theme.textDim
            }
        }
    }

    // Datos (editables en ambos modos)
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Field { visible: !d.isNew; id: personEdit; Layout.fillWidth: true; label: "Persona"; text: person.text; onEdited: person.text = text }
        DateField { id: date; Layout.preferredWidth: 170; label: d.lent ? "Fecha del préstamo" : "Fecha" }
    }
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            Text { text: "Fecha acordada de pago"; color: Theme.text; font.pixelSize: 14; Layout.fillWidth: true }
            Toggle { checked: d.hasDue; onToggled: d.hasDue = checked }
        }
        DateField { id: due; visible: d.hasDue; Layout.preferredWidth: 200 }
    }
    Field { id: note; Layout.fillWidth: true; label: "Nota"; placeholder: "Opcional: motivo, acuerdo…"; onAccepted: d.saveData() }

    footer: [
        Btn { visible: !d.isNew; variant: "danger"; iconName: "trash"; confirm: true; text: "Eliminar"; tip: "Borra el préstamo y sus movimientos"; onActivated: { Backend.removeLoan(d.lid); d.close() } },
        Btn {
            visible: !d.isNew && d.loan !== null && (d.loan.closed || !d.loan.settled)
            variant: "ghost"
            text: d.loan && d.loan.closed ? "Reabrir" : "Cerrar"
            tip: d.loan && d.loan.closed ? "" : "Darlo por terminado sin registrar más pagos"
            confirm: !(d.loan && d.loan.closed)
            onActivated: Backend.closeLoan(d.lid, !d.loan.closed)
        },
        Item { Layout.fillWidth: true },
        Btn { variant: "ghost"; text: d.isNew ? "Cancelar" : "Listo"; onActivated: d.close() },
        Btn { text: d.isNew ? "Guardar" : "Guardar datos"; onActivated: d.saveData() }
    ]
}
