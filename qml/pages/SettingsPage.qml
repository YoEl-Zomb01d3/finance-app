import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import Finanzas

ScrollPage {
    id: root
    required property var app
    readonly property bool tight: width < Theme.narrow

    PageHeader { title: "Ajustes" }

    // Ancho: dos columnas (general/datos/atajos | categorías); angosto: una sola.
    GridLayout {
        Layout.fillWidth: true
        columns: root.width >= 1080 ? 2 : 1
        columnSpacing: Theme.gap
        rowSpacing: Theme.gap
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: Theme.gap
            Surface {
                Layout.fillWidth: true
                Layout.preferredHeight: general.implicitHeight + 40
                ColumnLayout {
                    id: general
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 }
                    spacing: 16
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Tema"; color: Theme.text; font.pixelSize: 14; Layout.fillWidth: true }
                        Segmented {
                            implicitWidth: 200
                            options: ["Oscuro", "Claro"]
                            current: Theme.dark ? 0 : 1
                            onPicked: (i) => Backend.dark = i === 0
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.divider }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Column {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Ahorro mensual"; color: Theme.text; font.pixelSize: 14 }
                            Text { width: parent.width; wrapMode: Text.WordWrap; text: "Se separa antes de calcular lo disponible"; color: Theme.textFaint; font.pixelSize: 12 }
                        }
                        Field {
                            id: goal
                            Layout.preferredWidth: root.tight ? 120 : 150
                            money: true; prefix: "S/"
                            text: Backend.savingsGoal.replace("S/ ", "")
                            onAccepted: Backend.setSavingsGoal(text)
                            field.onEditingFinished: Backend.setSavingsGoal(text)
                        }
                    }
                }
            }

            Surface {
                Layout.fillWidth: true
                Layout.preferredHeight: dataCol.implicitHeight + 40
                ColumnLayout {
                    id: dataCol
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 }
                    spacing: 10
                    Heading { text: "Datos" }
                    RowLayout {
                        Layout.fillWidth: true
                        TextEdit {
                            Layout.fillWidth: true
                            text: Backend.dbPath
                            readOnly: true; selectByMouse: true
                            color: Theme.textDim; font.pixelSize: 13
                            selectionColor: Theme.primary
                            wrapMode: TextEdit.WrapAnywhere
                        }
                        Btn { compact: true; variant: "ghost"; iconName: "export"; text: root.tight ? "CSV" : "Exportar mes"; tip: "Movimientos del mes visible a CSV (Ctrl+E)"; onActivated: root.app.exportMonth() }
                Btn { compact: true; variant: "soft"; iconName: "save"; text: root.tight ? "Copia" : "Copia de seguridad"; tip: "Guardar una copia de la base de datos"; onActivated: saveDlg.open() }
                    }
                }
            }

            Surface {
                Layout.fillWidth: true
                Layout.preferredHeight: keysCol.implicitHeight + 40
                ColumnLayout {
                    id: keysCol
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 }
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        Heading { text: "Atajos de teclado"; Layout.fillWidth: true }
                        Btn { compact: true; variant: "ghost"; iconName: "keyboard"; text: "Ver todos"; tip: "F1"; onActivated: root.app.showShortcuts() }
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: keysCol.width > 520 ? 2 : 1
                        columnSpacing: 20
                        rowSpacing: 8
                        Repeater {
                            model: Hotkeys.groups[0].items.concat(Hotkeys.groups[1].items.slice(0, 4), Hotkeys.groups[3].items.slice(0, 3))
                            delegate: RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                spacing: 8
                                KeyCap { text: modelData[0] }
                                Text { text: modelData[1]; color: Theme.textDim; font.pixelSize: 12; elide: Text.ElideRight; Layout.fillWidth: true }
                            }
                        }
                    }
                }
            }
            Text { text: "Versión " + Qt.application.version; color: Theme.textFaint; font.pixelSize: 12 }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: Theme.gap
            Surface {
                Layout.fillWidth: true
                Layout.preferredHeight: catCol.implicitHeight + 40
                ColumnLayout {
                    id: catCol
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 }
                    spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.bottomMargin: 4
                        Heading { text: "Categorías"; Layout.fillWidth: true }
                        Text { text: "Tope mensual"; color: Theme.textFaint; font.pixelSize: 12; Layout.rightMargin: 52 }
                    }
                    Text { text: "Gastos"; color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium; Layout.topMargin: 0 }
                    Repeater {
                        model: Backend.categories.filter(c => !c.archived && !c.income)
                        delegate: RowLayout {
                            id: cr
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 8
                            Field {
                                Layout.fillWidth: true
                                text: cr.modelData.name
                                field.onEditingFinished: if (field.text !== cr.modelData.name) Backend.saveCategory({ id: cr.modelData.id, name: field.text })
                            }
                            Field {
                                Layout.preferredWidth: 140
                                enabled: !cr.modelData.income
                                opacity: cr.modelData.income ? 0 : 1
                                money: true; prefix: "S/"; placeholder: "—"
                                text: cr.modelData.budget > 0 ? Backend.money(cr.modelData.budget).replace("S/ ", "") : ""
                                field.onEditingFinished: Backend.saveCategory({ id: cr.modelData.id, budget: field.text })
                            }
                            Btn { compact: true; variant: "ghost"; iconName: "trash"; confirm: true; onActivated: Backend.saveCategory({ id: cr.modelData.id, archived: true }) }
                        }
                    }
                    Text { text: "Ingresos"; color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium; Layout.topMargin: 10 }
                    Repeater {
                        model: Backend.categories.filter(c => !c.archived && c.income)
                        delegate: RowLayout {
                            id: cr
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 8
                            Field {
                                Layout.fillWidth: true
                                text: cr.modelData.name
                                field.onEditingFinished: if (field.text !== cr.modelData.name) Backend.saveCategory({ id: cr.modelData.id, name: field.text })
                            }
                            Field {
                                Layout.preferredWidth: 140
                                enabled: !cr.modelData.income
                                opacity: cr.modelData.income ? 0 : 1
                                money: true; prefix: "S/"; placeholder: "—"
                                text: cr.modelData.budget > 0 ? Backend.money(cr.modelData.budget).replace("S/ ", "") : ""
                                field.onEditingFinished: Backend.saveCategory({ id: cr.modelData.id, budget: field.text })
                            }
                            Btn { compact: true; variant: "ghost"; iconName: "trash"; confirm: true; onActivated: Backend.saveCategory({ id: cr.modelData.id, archived: true }) }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        spacing: 8
                        Field { id: newCat; Layout.fillWidth: true; placeholder: "Nueva categoría" }
                        Btn { variant: "soft"; text: "Gasto"; iconName: root.tight ? "" : "plus"; enabled: newCat.text.trim() !== ""; onActivated: if (Backend.saveCategory({ name: newCat.text, income: false })) newCat.text = "" }
                        Btn { variant: "soft"; text: "Ingreso"; iconName: root.tight ? "" : "plus"; enabled: newCat.text.trim() !== ""; onActivated: if (Backend.saveCategory({ name: newCat.text, income: true })) newCat.text = "" }
                    }
                }
            }

        }
    }


    FileDialog {
        id: saveDlg
        fileMode: FileDialog.SaveFile
        defaultSuffix: "db"
        nameFilters: ["Base de datos (*.db)"]
        currentFile: "file:///finanzas-" + Backend.dateText(Backend.today()) + ".db"
        onAccepted: Backend.backup(selectedFile)
    }
}
