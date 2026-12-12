import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

Sheet {
    id: d
    property var aid: 0
    property int kind: 0
    property string color: palette[0]
    property bool spendable: true
    property bool archived: false
    readonly property var palette: ["#2F5BEA", "#7CC4F2", "#FF6B2C", "#E8452C", "#F4C531", "#C9B8F5", "#FF5DA2", "#22A699", "#EFE6D2", "#15120F"]
    title: aid ? "Editar cuenta" : "Nueva cuenta"

    function openWith(a) {
        aid = a ? a.id : 0
        name.text = a ? a.name : ""
        kind = a ? a.kind : 0
        color = a ? a.color : palette[0]
        spendable = a ? a.spendable : true
        archived = a ? a.archived : false
        const ob = a ? (a.kind === 2 ? -a.opening : a.opening) : 0
        opening.text = ob !== 0 ? (ob < 0 ? "-" : "") + Backend.money(Math.abs(ob)).replace("S/ ", "") : ""
        limit.text = a && a.limit > 0 ? Backend.money(a.limit).replace("S/ ", "") : ""
        closeDay.text = a && a.closeDay ? a.closeDay : ""
        dueDay.text = a && a.dueDay ? a.dueDay : ""
        open()
        name.field.forceActiveFocus()
    }
    function save() {
        if (Backend.saveAccount({ id: aid, name: name.text, kind: kind, opening: opening.text, limit: limit.text,
                                  closeDay: parseInt(closeDay.text) || 0, dueDay: parseInt(dueDay.text) || 0,
                                  spendable: spendable, color: color }))
            close()
    }

    Field { id: name; Layout.fillWidth: true; label: "Nombre"; onAccepted: d.save() }
    Column {
        Layout.fillWidth: true
        spacing: 6
        Label { text: "Tipo" }
        Segmented { width: parent.width; options: ["Débito", "Efectivo", "Crédito", "CTS"]; current: d.kind; onPicked: (i) => d.kind = i }
    }
    Field {
        id: opening
        Layout.fillWidth: true
        money: true; prefix: "S/"; placeholder: "0.00"
        label: d.kind === 2 ? "Deuda inicial" : "Saldo inicial"
    }
    RowLayout {
        Layout.fillWidth: true
        visible: d.kind === 2
        spacing: 12
        Field { id: limit; Layout.fillWidth: true; label: "Línea de crédito"; money: true; prefix: "S/" }
        Field { id: closeDay; Layout.preferredWidth: 100; label: "Día de cierre" }
        Field { id: dueDay; Layout.preferredWidth: 100; label: "Día de pago" }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: d.kind <= 1
        Text { text: "Cuenta como disponible"; color: Theme.text; font.pixelSize: 14; Layout.fillWidth: true }
        Toggle { id: sw; checked: d.spendable; onToggled: d.spendable = checked }
    }
    Column {
        spacing: 8
        Label { text: "Color" }
        Row {
            spacing: 8
            Repeater {
                model: d.palette
                delegate: Rectangle {
                    required property string modelData
                    readonly property bool sel: d.color.toLowerCase() === modelData.toLowerCase()
                    width: 24; height: 24; radius: 12
                    color: modelData
                    Rectangle {
                        anchors.centerIn: parent
                        width: 32; height: 32; radius: 16
                        color: "transparent"
                        border.width: 2
                        border.color: parent.modelData
                        opacity: parent.sel ? 1 : 0
                        scale: parent.sel ? 1 : 0.8
                        Behavior on opacity { OpacityAnimator { duration: Theme.med; easing.type: Theme.ease } }
                        Behavior on scale { ScaleAnimator { duration: Theme.med; easing.type: Theme.ease } }
                    }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: d.color = parent.modelData }
                }
            }
        }
    }

    footer: [
        Btn { variant: "danger"; visible: d.aid !== 0; text: d.archived ? "Reactivar" : "Archivar"; confirm: !d.archived
              onActivated: { Backend.archiveAccount(d.aid, !d.archived); d.close() } },
        Item { Layout.fillWidth: true },
        Btn { variant: "ghost"; text: "Cancelar"; onActivated: d.close() },
        Btn { text: "Guardar"; onActivated: d.save() }
    ]
}
