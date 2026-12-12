import QtQuick
import QtQuick.Layouts
import Finanzas

Sheet {
    id: d
    property var pid: 0
    property int mode: 0
    property int cuotas: 6
    readonly property var cuotaOpts: [3, 6, 12, 18, 24]
    readonly property var sim: pid === 0 ? Backend.simulate(amount.text, target.value) : ({ valid: false })
    readonly property color simColor: Theme.toneColor(sim.tone || "ok")
    title: pid ? "Editar compra" : "Planificar compra"

    function openWith(p) {
        pid = p ? p.id : 0
        name.text = p ? p.name : ""
        amount.text = p ? Backend.money(p.amount).replace("S/ ", "") : ""
        target.value = p ? p.targetYM : Backend.currentMonth + 1
        mode = p ? p.mode : 0
        cuotas = p && p.mode === 1 ? p.installments : 6
        if (p) { acc.currentId = p.account; cat.currentId = p.category }
        open()
        name.field.forceActiveFocus()
    }
    function save() {
        if (Backend.savePlanned({ id: pid, name: name.text, amount: amount.text, targetYM: target.value, mode: mode,
                                  installments: cuotas, account: acc.currentId, category: cat.currentId }))
            close()
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Field { id: name; Layout.fillWidth: true; label: "Qué"; onAccepted: d.save() }
        Field { id: amount; Layout.preferredWidth: 150; label: "Precio"; money: true; prefix: "S/"; onAccepted: d.save() }
    }
    MonthStepper { id: target; Layout.fillWidth: true; label: "Mes"; minimum: d.pid ? 0 : Backend.currentMonth }

    // ¿Me alcanza? — se recalcula en vivo
    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: d.sim.valid === true ? simCol.implicitHeight + 24 : 0
        clip: true
        visible: Layout.preferredHeight > 0.5
        radius: Theme.rSmall
        color: d.sim.tone === "ok" ? Theme.primarySoft : d.sim.tone === "over" ? Theme.badSoft : Qt.rgba(d.simColor.r, d.simColor.g, d.simColor.b, 0.10)
        opacity: d.sim.valid === true ? 1 : 0
        Behavior on Layout.preferredHeight { NumberAnimation { duration: Theme.slow; easing.type: Theme.ease } }
        Behavior on opacity { NumberAnimation { duration: Theme.med } }
        Behavior on color { ColorAnimation { duration: Theme.med } }
        ColumnLayout {
            id: simCol
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
            spacing: 4
            Text {
                Layout.fillWidth: true; wrapMode: Text.WordWrap
                text: d.sim.verdict || ""
                color: d.sim.tone === "ok" ? Theme.primary : d.simColor
                font.pixelSize: 13; font.weight: Font.Medium
            }
            Text {
                Layout.fillWidth: true; wrapMode: Text.WordWrap
                color: Theme.textDim; font.pixelSize: 12; font.features: Theme.tnum
                text: d.sim.valid ? "Ahorrando " + Backend.money(d.sim.saveUpPerMonth) + "/mes · 6 cuotas de " + Backend.money(d.sim.cuota6)
                                    + " · 12 cuotas de " + Backend.money(d.sim.cuota12) : ""
            }
        }
    }

    Column {
        Layout.fillWidth: true
        spacing: 6
        Label { text: "Forma de pago" }
        Segmented { width: parent.width; options: ["Pago único", "En cuotas", "Ahorrar hasta ese mes"]; current: d.mode; onPicked: (i) => d.mode = i }
    }
    Segmented {
        Layout.fillWidth: true
        visible: d.mode === 1
        options: d.cuotaOpts.map(n => n + " cuotas")
        current: Math.max(0, d.cuotaOpts.indexOf(d.cuotas))
        onPicked: (i) => d.cuotas = d.cuotaOpts[i]
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Combo { id: acc; Layout.fillWidth: true; Layout.preferredWidth: 1; label: d.mode === 1 ? "Tarjeta" : "Cuenta"
                model: Backend.accounts.filter(a => !a.archived && (d.mode !== 1 || a.kind === 2)) }
        Combo { id: cat; Layout.fillWidth: true; Layout.preferredWidth: 1; label: "Categoría"
                model: Backend.categories.filter(c => !c.archived && !c.income) }
    }

    footer: [
        Btn { variant: "danger"; iconName: "trash"; text: "Eliminar"; confirm: true; visible: d.pid !== 0; onActivated: { Backend.removePlanned(d.pid); d.close() } },
        Item { Layout.fillWidth: true },
        Btn { variant: "ghost"; text: "Cancelar"; onActivated: d.close() },
        Btn { text: "Guardar"; onActivated: d.save() }
    ]
}
