import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore
import QtQuick.Dialogs
import Finanzas

ApplicationWindow {
    id: win
    width: 1280
    height: 820
    minimumWidth: 640
    minimumHeight: 520
    visible: true
    title: "Finanzas"
    color: Theme.bg

    property int page: 0
    // Menú lateral: completo en ventanas anchas, solo íconos en angostas.
    readonly property bool railMode: width < Theme.sidebarCollapse
    readonly property var pages: [
        { icon: "home", text: "Resumen" },
        { icon: "list", text: "Movimientos" },
        { icon: "wallet", text: "Cuentas" },
        { icon: "calendar", text: "Planificar" },
        { icon: "users", text: "Préstamos" },
        { icon: "sliders", text: "Ajustes" }
    ]

    // API para las páginas
    // Arranque rápido: al iniciar solo se crea la página visible. Tras el primer cuadro
    // (booted) el resto de páginas y diálogos se arman en segundo plano, sin bloquear.
    property bool booted: false
    Connections {
        target: win
        enabled: !win.booted
        function onFrameSwapped() { win.booted = true }
    }
    // Devuelve el diálogo; si aún se está creando en segundo plano, lo termina al instante.
    function dlg(loader) {
        if (!loader.item) { loader.asynchronous = false; loader.active = true }
        return loader.item
    }

    function newTxn(kind) { dlg(txnL).openNew(kind) }
    function editTxn(id) { dlg(txnL).openEdit(id) }
    function editAccount(a) { dlg(accountL).openWith(a) }
    function editRecurring(r) { dlg(recurringL).openWith(r) }
    function editPlanned(p) { dlg(plannedL).openWith(p) }
    function quickAdd() { dlg(quickL).open() }
    function newLoan(lent) { dlg(loanL).openNew(lent) }
    function openLoan(id) { dlg(loanL).openLoan(id) }
    function findTxn() { page = 1; pageRepeater.itemAt(1).item.focusSearch() }
    function exportMonth() { exportDlg.open() }
    function showShortcuts() { dlg(shortcutsL).open() }
    function closeDialogs() {
        for (const l of [txnL, accountL, recurringL, plannedL, quickL, loanL, shortcutsL]) if (l.item) l.item.close()
    }

    // La ventana recuerda tamaño, posición y página.
    Settings {
        category: "window"
        property alias x: win.x
        property alias y: win.y
        property alias width: win.width
        property alias height: win.height
        property alias page: win.page
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ---------- Barra lateral ----------
        Item {
            Layout.fillHeight: true
            Layout.preferredWidth: win.railMode ? 68 : 220
            ColumnLayout {
                anchors { fill: parent; margins: win.railMode ? 12 : 14; topMargin: 20 }
                spacing: 2

                RowLayout {
                    Layout.leftMargin: win.railMode ? 8 : 10
                    Layout.bottomMargin: 22
                    spacing: 10
                    Rectangle {
                        width: 30; height: 30; radius: 9
                        color: Theme.tiles.blue
                        Icon { anchors.centerIn: parent; name: "wallet"; color: "#F7F2E6"; size: 17 }
                    }
                    Text { visible: !win.railMode; text: "Finanzas"; color: Theme.text; font.pixelSize: 17; font.weight: Font.Bold; font.letterSpacing: -0.3 }
                }

                Item {
                    id: nav
                    Layout.fillWidth: true
                    Layout.preferredHeight: win.pages.length * 40
                    // Indicador único que se desliza entre opciones
                    Rectangle {
                        width: parent.width
                        height: 36
                        radius: height / 2
                        y: win.page * 40 + 2
                        color: Theme.ink
                        Behavior on y { YAnimator { duration: Theme.med; easing.type: Theme.ease } }
                    }
                    Column {
                        anchors.fill: parent
                        Repeater {
                            model: win.pages
                            delegate: Item {
                                id: ni
                                required property var modelData
                                required property int index
                                readonly property bool active: win.page === index
                                width: nav.width
                                height: 40
                                Rectangle {
                                    anchors { fill: parent; topMargin: 2; bottomMargin: 2 }
                                    radius: height / 2
                                    color: nma.containsMouse && !ni.active ? Theme.hover : "transparent"
                                    Behavior on color { ColorAnimation { duration: Theme.fast } }
                                }
                                Row {
                                    anchors { left: parent.left; leftMargin: win.railMode ? 12 : 14; verticalCenter: parent.verticalCenter }
                                    spacing: 12
                                    Icon {
                                        name: ni.modelData.icon
                                        color: ni.active ? Theme.inkText : Theme.textDim
                                        anchors.verticalCenter: parent.verticalCenter
                                        Behavior on color { ColorAnimation { duration: Theme.med; easing.type: Theme.ease } }
                                    }
                                    Text {
                                        visible: !win.railMode
                                        text: ni.modelData.text
                                        color: ni.active ? Theme.inkText : Theme.textDim
                                        font.pixelSize: 14
                                        font.weight: ni.active ? Font.DemiBold : Font.Medium
                                        anchors.verticalCenter: parent.verticalCenter
                                        Behavior on color { ColorAnimation { duration: Theme.med; easing.type: Theme.ease } }
                                    }
                                }
                                MouseArea { id: nma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: win.page = ni.index }
                                ToolTip {
                                    visible: win.railMode && nma.containsMouse
                                    delay: 300
                                    x: parent.width + 8; y: (parent.height - height) / 2
                                    padding: 7
                                    contentItem: Text { text: ni.modelData.text + "  ·  Ctrl+" + (ni.index + 1); color: Theme.inkText; font.pixelSize: 12; font.weight: Font.Medium }
                                    background: Rectangle { color: Theme.ink; radius: 8 }
                                }
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                Btn {
                    Layout.fillWidth: true
                    variant: "soft"
                    iconName: "bolt"
                    text: win.railMode ? "" : "Registro rápido"
                    tip: "Registro rápido (Ctrl+K)"
                    onActivated: win.quickAdd()
                }
                Btn {
                    Layout.fillWidth: true
                    text: win.railMode ? "" : "Nuevo movimiento"
                    iconName: "plus"
                    tip: win.railMode ? "Nuevo movimiento (Ctrl+N)" : ""
                    onActivated: win.newTxn(0)
                }
                Btn {
                    Layout.fillWidth: true
                    variant: "ghost"
                    iconName: Theme.dark ? "sun" : "moon"
                    text: win.railMode ? "" : Theme.dark ? "Tema claro" : "Tema oscuro"
                    tip: win.railMode ? (Theme.dark ? "Tema claro" : "Tema oscuro") : ""
                    onActivated: Backend.dark = !Backend.dark
                }
            }
            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.divider }
        }

        // ---------- Páginas ----------
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: win.width < 800 ? 16 : 24
            Layout.rightMargin: win.width < 800 ? 8 : 14
            Layout.bottomMargin: 0
            Repeater {
                id: pageRepeater
                model: [dashboardC, movementsC, accountsC, plannerC, loansC, settingsC]
                // La página visible se crea ya; las demás en segundo plano tras el primer cuadro.
                // Una vez creadas quedan vivas: cambiar de página no crea nada, solo cambia la opacidad.
                delegate: Loader {
                    required property var modelData
                    required property int index
                    readonly property bool current: win.page === index
                    anchors.fill: parent
                    active: current || win.booted
                    asynchronous: !current
                    sourceComponent: modelData
                    // Fundido en el hilo de render. Una página con opacidad 0 no se dibuja (el renderer la salta),
                    // así que no hace falta ocultarla: se evita relayout al volver a mostrarla.
                    opacity: current ? 1 : 0
                    enabled: current
                    z: current ? 1 : 0
                    Behavior on opacity { OpacityAnimator { duration: Theme.med; easing.type: Theme.ease } }
                }
            }
        }
    }

    Component { id: dashboardC; Dashboard { app: win } }
    Component { id: movementsC; Movements { app: win } }
    Component { id: accountsC; Accounts { app: win } }
    Component { id: plannerC; Planner { app: win } }
    Component { id: loansC; Loans { app: win } }
    Component { id: settingsC; SettingsPage { app: win } }

    // Diálogos: se crean en segundo plano después del primer cuadro (no retrasan el arranque).
    Loader { id: txnL; active: win.booted; asynchronous: true; sourceComponent: Component { TxnDialog {} } }
    Loader { id: accountL; active: win.booted; asynchronous: true; sourceComponent: Component { AccountDialog {} } }
    Loader { id: recurringL; active: win.booted; asynchronous: true; sourceComponent: Component { RecurringDialog {} } }
    Loader { id: plannedL; active: win.booted; asynchronous: true; sourceComponent: Component { PlannedDialog {} } }
    Loader { id: quickL; active: win.booted; asynchronous: true; sourceComponent: Component { QuickDialog {} } }
    Loader { id: loanL; active: win.booted; asynchronous: true; sourceComponent: Component { LoanDialog {} } }
    Loader { id: shortcutsL; active: win.booted; asynchronous: true; sourceComponent: Component { ShortcutsDialog {} } }
    FileDialog {
        id: exportDlg
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        nameFilters: ["CSV (*.csv)"]
        currentFile: "file:///movimientos-" + Backend.dateText(Backend.dayOf(Backend.month, 1)).slice(0, 7) + ".csv"
        onAccepted: Backend.exportCsv(selectedFile)
    }
    Toast {}

    Shortcut { sequence: "Ctrl+N"; onActivated: win.newTxn(0) }
    Shortcut { sequence: "Ctrl+I"; onActivated: win.newTxn(1) }
    Shortcut { sequence: "Ctrl+T"; onActivated: win.newTxn(2) }
    Shortcut { sequence: "Ctrl+K"; onActivated: win.quickAdd() }
    Shortcut { sequence: "Ctrl+Z"; onActivated: Backend.undo() }
    Shortcut { sequence: "Alt+Left"; onActivated: Backend.prevMonth() }
    Shortcut { sequence: "Alt+Right"; onActivated: Backend.nextMonth() }
    Shortcut { sequence: "Ctrl+1"; onActivated: win.page = 0 }
    Shortcut { sequence: "Ctrl+2"; onActivated: win.page = 1 }
    Shortcut { sequence: "Ctrl+3"; onActivated: win.page = 2 }
    Shortcut { sequence: "Ctrl+4"; onActivated: win.page = 3 }
    Shortcut { sequence: "Ctrl+5"; onActivated: win.page = 4 }
    Shortcut { sequence: "Ctrl+6"; onActivated: win.page = 5 }
    Shortcut { sequence: "Ctrl+L"; onActivated: win.newLoan(true) }
    Shortcut { sequence: "Ctrl+F"; onActivated: win.findTxn() }
    Shortcut { sequence: "Ctrl+E"; onActivated: win.exportMonth() }
    Shortcut { sequence: "Ctrl+Shift+L"; onActivated: Backend.dark = !Backend.dark }
    Shortcut { sequence: "Ctrl+Home"; onActivated: Backend.goToday() }
    Shortcut { sequences: ["F1", "Ctrl+/"]; onActivated: win.showShortcuts() }
}
