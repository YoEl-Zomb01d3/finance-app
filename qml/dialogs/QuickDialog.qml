import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

// Registro rápido (Ctrl+K): una frase → un movimiento. La vista previa se calcula en C++
// en cada tecla (microsegundos), así ves qué se va a guardar antes de presionar Enter.
Popup {
    id: root
    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: Math.max(24, parent.height * 0.18)
    width: Math.min(560, parent.width - 32)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property var preview: ({ ok: false })
    readonly property var examples: [
        "35.50 almuerzo efectivo",
        "12 taxi ayer",
        "+600 quincena sueldo",
        "300 zapatillas io 3 cuotas"
    ]

    // Fijados primero, luego frecuentes (sin repetir).
    readonly property var suggestions: {
        const pins = Backend.quickPins.map(t => ({ text: t, pinned: true, sub: "Fijado" }))
        const fr = Backend.frequents.filter(f => !Backend.quickPins.includes(f.text))
                       .map(f => ({ text: f.text, pinned: false, sub: (f.category ? f.category + " · " : "") + f.count + " veces en los últimos meses" }))
        return pins.concat(fr).slice(0, 9)
    }
    property int cursor: -1
    function pick(i) {
        if (i < 0 || i >= suggestions.length) return
        input.text = suggestions[i].text
        input.cursorPosition = input.text.length
        input.forceActiveFocus()
    }

    onAboutToShow: { input.text = ""; preview = { ok: false }; cursor = -1 }
    onOpened: input.forceActiveFocus()

    function submit() {
        if (!preview.ok) return
        if (Backend.quickAdd(input.text)) { input.text = ""; preview = { ok: false } }
    }

    Overlay.modal: Rectangle { color: Theme.scrim }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.med; easing.type: Theme.ease }
        NumberAnimation { property: "y"; from: root.y - 8; to: root.y; duration: Theme.med; easing.type: Theme.ease }
    }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }
    background: Surface { elevatedSurface: true; radius: 16 }

    contentItem: ColumnLayout {
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 6
            Layout.leftMargin: 16
            spacing: 10
            Icon { name: "bolt"; size: 18; color: Theme.textDim }
            TextField {
                id: input
                objectName: "quickInput"
                Layout.fillWidth: true
                implicitHeight: 48
                placeholderText: "Monto y descripción…  ej. 25 almuerzo"
                placeholderTextColor: Theme.textFaint
                color: Theme.text
                selectionColor: Theme.primary
                selectedTextColor: Theme.primaryInk
                font.pixelSize: 16
                font.features: Theme.tnum
                background: null
                onTextChanged: root.preview = text.trim() === "" ? { ok: false } : Backend.quickPreview(text)
                onAccepted: {
                    if (text.trim() === "" && root.cursor >= 0) root.pick(root.cursor)
                    else root.submit()
                }
                Keys.onEscapePressed: root.close()
                Keys.onDownPressed: if (text.trim() === "") root.cursor = Math.min(root.suggestions.length - 1, root.cursor + 1)
                Keys.onUpPressed: if (text.trim() === "") root.cursor = Math.max(-1, root.cursor - 1)
                Keys.onPressed: (e) => {
                    if ((e.modifiers & Qt.AltModifier) && e.key >= Qt.Key_1 && e.key <= Qt.Key_9) { root.pick(e.key - Qt.Key_1); e.accepted = true }
                    else if ((e.modifiers & Qt.ControlModifier) && e.key === Qt.Key_P && root.preview.ok) { Backend.pinQuick(text); e.accepted = true }
                }
            }
            Btn {
                visible: root.preview.ok && !Backend.quickPins.includes(input.text.trim().replace(/\s+/g, " "))
                compact: true; variant: "ghost"; iconName: "pin"
                tip: "Fijar como atajo (Ctrl+P)"
                onActivated: Backend.pinQuick(input.text)
            }
            Text { text: "Enter"; visible: root.preview.ok; color: Theme.textFaint; font.pixelSize: 12; Layout.rightMargin: 10 }
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.divider }

        // Vista previa: lo que se va a guardar
        Flow {
            visible: root.preview.ok
            Layout.fillWidth: true
            Layout.margins: 16
            spacing: 6
            Repeater {
                model: root.preview.ok ? [
                    { k: root.preview.income ? "Ingreso" : "Gasto", v: root.preview.amount, strong: true },
                    { k: "Cuenta", v: root.preview.account },
                    { k: "Categoría", v: root.preview.category || "—" },
                    { k: "Fecha", v: root.preview.date },
                    { k: "Nota", v: root.preview.note || "—" }
                ].concat(root.preview.installments > 1 ? [{ k: "Cuotas", v: root.preview.installments }] : []) : []
                delegate: Rectangle {
                    required property var modelData
                    height: 30
                    width: chipRow.implicitWidth + 20
                    radius: 8
                    color: Theme.hover
                    Row {
                        id: chipRow
                        anchors.centerIn: parent
                        spacing: 6
                        Text { text: modelData.k; color: Theme.textFaint; font.pixelSize: 12; anchors.verticalCenter: parent.verticalCenter }
                        Text {
                            text: modelData.v
                            color: Theme.text
                            font.pixelSize: 13
                            font.weight: modelData.strong ? Font.DemiBold : Font.Normal
                            font.features: Theme.tnum
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                }
            }
        }
        Text {
            visible: root.preview.ok && root.preview.learned
            Layout.leftMargin: 18
            Layout.bottomMargin: 14
            Layout.topMargin: -6
            text: "Cuenta y categoría tomadas de un movimiento parecido que ya registraste."
            color: Theme.textFaint; font.pixelSize: 12
        }

        // Sugerencias: atajos fijados + movimientos que repites (detectados solos). Alt+1…9 los elige.
        ColumnLayout {
            visible: !root.preview.ok
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 0
            Text {
                visible: input.text.trim() !== ""
                Layout.leftMargin: 8; Layout.topMargin: 4; Layout.bottomMargin: 4
                text: "Falta el monto"
                color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium
            }
            Repeater {
                model: input.text.trim() === "" ? root.suggestions : []
                delegate: Rectangle {
                    id: sug
                    required property var modelData
                    required property int index
                    readonly property bool sel: root.cursor === index
                    Layout.fillWidth: true
                    height: 44
                    radius: 8
                    color: sel || ema.containsMouse ? Theme.hover : "transparent"
                    RowLayout {
                        anchors { fill: parent; leftMargin: 8; rightMargin: 6 }
                        spacing: 10
                        Icon { name: sug.modelData.pinned ? "pin" : "bolt"; size: 14; color: Theme.textFaint }
                        Column {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            spacing: 1
                            Text { width: parent.width; text: sug.modelData.text; color: Theme.text; font.pixelSize: 13; font.features: Theme.tnum; elide: Text.ElideRight }
                            Text { width: parent.width; text: sug.modelData.sub; color: Theme.textFaint; font.pixelSize: 11; elide: Text.ElideRight }
                        }
                        Btn {
                            visible: ema.containsMouse || hovered
                            compact: true; variant: "ghost"
                            iconName: sug.modelData.pinned ? "x" : "pin"
                            tip: sug.modelData.pinned ? "Quitar de fijados" : "Fijar arriba"
                            onActivated: sug.modelData.pinned ? Backend.unpinQuick(sug.modelData.text) : Backend.pinQuick(sug.modelData.text)
                        }
                        Text {
                            visible: sug.index < 9
                            text: "Alt+" + (sug.index + 1)
                            color: Theme.textFaint; font.pixelSize: 11
                        }
                    }
                    MouseArea {
                        id: ema
                        anchors.fill: parent
                        z: -1
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.pick(sug.index)
                    }
                }
            }
            Text {
                visible: input.text.trim() === "" && root.suggestions.length === 0
                Layout.leftMargin: 8; Layout.topMargin: 4; Layout.bottomMargin: 4
                text: "Ejemplos"
                color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium
            }
            Repeater {
                model: input.text.trim() === "" && root.suggestions.length === 0 ? root.examples : []
                delegate: Rectangle {
                    required property string modelData
                    Layout.fillWidth: true
                    height: 34
                    radius: 8
                    color: xma.containsMouse ? Theme.hover : "transparent"
                    Text { anchors { left: parent.left; leftMargin: 8; verticalCenter: parent.verticalCenter }
                           text: modelData; color: Theme.textDim; font.pixelSize: 13; font.features: Theme.tnum }
                    MouseArea { id: xma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: { input.text = modelData; input.forceActiveFocus() } }
                }
            }
            Text {
                Layout.fillWidth: true
                Layout.margins: 8
                wrapMode: Text.WordWrap
                text: root.suggestions.length > 0
                      ? "↑ ↓ para elegir · Enter para usar · Los que repites aparecen solos; fija los tuyos con el pin."
                      : "Empieza con + para un ingreso. Puedes nombrar la cuenta (efectivo, io, sueldo), la categoría, “ayer” o “3 cuotas”. Lo que registres seguido aparecerá aquí."
                color: Theme.textFaint; font.pixelSize: 12
            }
        }
    }
}
