import QtQuick
import QtQuick.Layouts
import Finanzas

Sheet {
    id: d
    property var tid: 0
    property int kind: 0
    property int cuotas: 1
    readonly property var cuotaOpts: [1, 2, 3, 6, 12, 24]
    readonly property var accs: Backend.accounts.filter(a => !a.archived)
    readonly property var cats: Backend.categories.filter(c => !c.archived && c.income === (kind === 1))
    readonly property bool isCredit: acc.currentItem !== null && acc.currentItem.kind === 2
    readonly property real amountCents: Backend.parseMoney(amount.text)
    title: tid ? "Editar movimiento" : "Nuevo movimiento"

    function openNew(k) {
        tid = 0; kind = k; cuotas = 1
        amount.text = ""; note.text = ""
        date.value = Backend.today()
        open()
        amount.field.forceActiveFocus()
    }
    function openEdit(id) {
        const t = Backend.txn(id)
        if (!t.id) return
        tid = t.id; kind = t.kind; cuotas = t.installments
        amount.text = t.amount; note.text = t.note
        date.value = Backend.parseDate(t.date)
        acc.currentId = t.account; to.currentId = t.toAccount; cat.currentId = t.category
        open()
    }
    function save() {
        if (Backend.saveTxn({ id: tid, kind: kind, amount: amount.text, date: Backend.dateText(date.value),
                              account: acc.currentId, toAccount: to.currentId, category: cat.currentId,
                              installments: kind === 0 && isCredit ? cuotas : 1, note: note.text }))
            close()
    }

    Segmented {
        Layout.fillWidth: true
        options: ["Gasto", "Ingreso", "Transferencia"]
        current: d.kind
        onPicked: (i) => d.kind = i
    }
    Field { id: amount; Layout.fillWidth: true; label: "Monto"; money: true; prefix: "S/"; placeholder: "0.00"; onAccepted: d.save() }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Combo { id: acc; Layout.fillWidth: true; Layout.preferredWidth: 1; label: d.kind === 2 ? "Desde" : "Cuenta"; model: d.accs }
        Combo { id: to; Layout.fillWidth: true; Layout.preferredWidth: 1; visible: d.kind === 2; label: "Hacia"; model: d.accs.filter(a => a.id !== acc.currentId) }
        Combo { id: cat; Layout.fillWidth: true; Layout.preferredWidth: 1; visible: d.kind !== 2; label: "Categoría"; model: d.cats }
    }
    Column {
        Layout.fillWidth: true
        visible: d.kind === 0 && d.isCredit
        spacing: 6
        RowLayout {
            width: parent.width
            Label { text: "Cuotas"; Layout.fillWidth: true }
            Label {
                visible: d.cuotas > 1 && d.amountCents > 0
                text: d.cuotas + " × " + Backend.money(Math.ceil(d.amountCents / d.cuotas))
                font.features: Theme.tnum
            }
        }
        Segmented {
            width: parent.width
            options: d.cuotaOpts.map(n => n === 1 ? "Sin cuotas" : n + "")
            current: Math.max(0, d.cuotaOpts.indexOf(d.cuotas))
            onPicked: (i) => d.cuotas = d.cuotaOpts[i]
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        DateField { id: date; Layout.preferredWidth: 170; label: "Fecha" }
        Field { id: note; Layout.fillWidth: true; label: "Descripción"; placeholder: "Opcional"; onAccepted: d.save() }
    }

    footer: [
        Btn { variant: "danger"; iconName: "trash"; text: "Eliminar"; visible: d.tid !== 0; onActivated: { Backend.removeTxn(d.tid); d.close() } },
        Item { Layout.fillWidth: true },
        Btn { variant: "ghost"; text: "Cancelar"; onActivated: d.close() },
        Btn { text: "Guardar"; onActivated: d.save() }
    ]
}
