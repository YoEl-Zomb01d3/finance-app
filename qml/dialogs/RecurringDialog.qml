import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

Sheet {
    id: d
    property var rid: 0
    property int type: 0          // 0 ingreso fijo, 1 ingreso pasivo, 2 gasto fijo
    property int mask: 4095
    property bool hasEnd: false
    property bool active: true
    readonly property var monthsShort: ["Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Sep", "Oct", "Nov", "Dic"]
    title: rid ? "Editar fijo" : "Nuevo fijo"

    function openWith(r) {
        rid = r ? r.id : 0
        type = r ? r.type : 0
        name.text = r ? r.name : ""
        amount.text = r ? Backend.money(r.amount).replace("S/ ", "") : ""
        day.text = r ? r.day : "1"
        mask = r ? r.monthMask : 4095
        start.value = r ? r.startYM : Backend.currentMonth
        hasEnd = r ? r.endYM > 0 : false
        end.value = r && r.endYM > 0 ? r.endYM : Backend.currentMonth + 11
        active = r ? r.active : true
        if (r) { acc.currentId = r.account; cat.currentId = r.category }
        open()
        name.field.forceActiveFocus()
    }
    function save() {
        if (Backend.saveRecurring({ id: rid, type: type, name: name.text, amount: amount.text, account: acc.currentId,
                                    category: cat.currentId, day: parseInt(day.text) || 1, monthMask: mask,
                                    startYM: start.value, endYM: hasEnd ? end.value : 0, active: active }))
            close()
    }

    Segmented { Layout.fillWidth: true; options: ["Ingreso fijo", "Ingreso pasivo", "Gasto fijo"]; current: d.type; onPicked: (i) => d.type = i }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Field { id: name; Layout.fillWidth: true; label: "Nombre"; onAccepted: d.save() }
        Field { id: amount; Layout.preferredWidth: 150; label: "Monto"; money: true; prefix: "S/"; onAccepted: d.save() }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Combo { id: acc; Layout.fillWidth: true; Layout.preferredWidth: 1; label: "Cuenta"; model: Backend.accounts.filter(a => !a.archived) }
        Combo { id: cat; Layout.fillWidth: true; Layout.preferredWidth: 1; label: "Categoría"; model: Backend.categories.filter(c => !c.archived && c.income === (d.type !== 2)) }
        Field { id: day; Layout.preferredWidth: 70; label: "Día" }
    }
    Column {
        Layout.fillWidth: true
        spacing: 6
        RowLayout {
            width: parent.width
            Label { text: "Meses"; Layout.fillWidth: true }
            Btn { compact: true; variant: "ghost"; text: "Todos"; onActivated: d.mask = 4095 }
            Btn { compact: true; variant: "ghost"; text: "Jul + Dic"; onActivated: d.mask = (1 << 6) | (1 << 11) }
            Btn { compact: true; variant: "ghost"; text: "May + Nov"; onActivated: d.mask = (1 << 4) | (1 << 10) }
        }
        Grid {
            width: parent.width
            columns: 6
            spacing: 6
            Repeater {
                model: 12
                delegate: Rectangle {
                    id: chip
                    required property int index
                    readonly property bool sel: (d.mask >> index) & 1
                    width: (parent.width - 30) / 6
                    height: 30
                    radius: 8
                    color: sel ? Theme.primarySoft : cm.containsMouse ? Theme.hover : "transparent"
                    border.color: sel ? "transparent" : Theme.border
                    Behavior on color { ColorAnimation { duration: Theme.fast } }
                    Text {
                        anchors.centerIn: parent
                        text: d.monthsShort[chip.index]
                        color: chip.sel ? Theme.primary : Theme.textDim
                        font.pixelSize: 12; font.weight: chip.sel ? Font.DemiBold : Font.Normal
                    }
                    MouseArea { id: cm; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: d.mask ^= (1 << chip.index) }
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        MonthStepper { id: start; Layout.fillWidth: true; Layout.preferredWidth: 1; label: "Desde" }
        MonthStepper { id: end; Layout.fillWidth: true; Layout.preferredWidth: 1; label: "Hasta"; enabled: d.hasEnd; opacity: d.hasEnd ? 1 : 0.4
                       Behavior on opacity { OpacityAnimator { duration: Theme.med } } }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 16
        Repeater {
            model: [{ t: "Tiene fin", k: "hasEnd" }, { t: "Activo", k: "active" }]
            delegate: RowLayout {
                required property var modelData
                spacing: 8
                Toggle { id: s; checked: d[modelData.k]; onToggled: d[modelData.k] = checked }
                Text { text: modelData.t; color: Theme.text; font.pixelSize: 13 }
            }
        }
    }

    footer: [
        Btn { variant: "danger"; iconName: "trash"; text: "Eliminar"; confirm: true; visible: d.rid !== 0; onActivated: { Backend.removeRecurring(d.rid); d.close() } },
        Item { Layout.fillWidth: true },
        Btn { variant: "ghost"; text: "Cancelar"; onActivated: d.close() },
        Btn { text: "Guardar"; onActivated: d.save() }
    ]
}
