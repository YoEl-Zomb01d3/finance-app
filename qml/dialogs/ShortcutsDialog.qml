import QtQuick
import QtQuick.Layouts
import Finanzas

// Ayuda de atajos (F1 / Ctrl+/).
Sheet {
    id: d
    title: "Atajos de teclado"
    width: Math.min(720, parent ? parent.width - 32 : 720)

    GridLayout {
        Layout.fillWidth: true
        columns: d.width > 600 ? 2 : 1
        columnSpacing: 28
        rowSpacing: 18
        Repeater {
            model: Hotkeys.groups
            delegate: ColumnLayout {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: 8
                Label { text: modelData.name }
                Repeater {
                    model: modelData.items
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Text { text: modelData[1]; color: Theme.textDim; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
                        KeyCap { text: modelData[0] }
                    }
                }
            }
        }
    }
    footer: [ Item { Layout.fillWidth: true }, Btn { text: "Entendido"; onActivated: d.close() } ]
}
