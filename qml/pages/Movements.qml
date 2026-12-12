import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Finanzas

ColumnLayout {
    id: root
    required property var app
    spacing: Theme.gap
    // Anchos: los botones pierden el texto primero, luego el selector de cuenta se achica.
    readonly property bool roomy: width >= Theme.medium
    readonly property bool tight: width < Theme.narrow

    function focusSearch() { search.field.forceActiveFocus(); search.field.selectAll() }

    PageHeader {
        title: "Movimientos"
        MonthBar { visible: Backend.txnQuery === ""; compact: root.tight }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Field {
            id: search
            Layout.fillWidth: true
            Layout.minimumWidth: 110
            Layout.maximumWidth: 320
            iconName: "search"
            placeholder: "Buscar"
            text: Backend.txnQuery
            onEdited: searchDelay.restart()
            Timer { id: searchDelay; interval: 160; onTriggered: Backend.txnQuery = search.text }
            handleEscape: text !== ""
            onDownPressed: { list.forceActiveFocus(); list.currentIndex = 0 }
            onEscapePressed: if (text !== "") { search.text = ""; Backend.txnQuery = "" }
        }
        Combo {
            Layout.preferredWidth: root.tight ? 150 : 210
            Layout.minimumWidth: 120
            model: [{ id: 0, name: "Todas las cuentas" }].concat(Backend.accounts.filter(a => !a.archived))
            currentId: Backend.txnAccount
            onActivated: (id) => Backend.txnAccount = id
        }
        Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
        Btn { variant: "ghost"; iconName: "bolt"; text: root.roomy ? "Rápido" : ""; tip: "Registro rápido (Ctrl+K)"; onActivated: root.app.quickAdd() }
        Btn { variant: "ghost"; iconName: "expense"; text: root.roomy ? "Gasto" : ""; tip: "Nuevo gasto (Ctrl+N)"; onActivated: root.app.newTxn(0) }
        Btn { variant: "ghost"; iconName: "income"; text: root.roomy ? "Ingreso" : ""; tip: "Nuevo ingreso (Ctrl+I)"; onActivated: root.app.newTxn(1) }
        Btn { variant: "ghost"; iconName: "transfer"; text: root.roomy ? "Transferencia" : ""; tip: "Transferencia (Ctrl+T)"; onActivated: root.app.newTxn(2) }
    }

    Surface {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.bottomMargin: 20

        Text {
            anchors.centerIn: parent
            visible: list.count === 0
            text: Backend.txnQuery ? "Sin resultados" : "Sin movimientos este mes"
            color: Theme.textFaint; font.pixelSize: 14
        }
        Btn {
            visible: list.count === 0 && Backend.txnQuery === ""
            anchors { horizontalCenter: parent.horizontalCenter; top: parent.verticalCenter; topMargin: 22 }
            variant: "soft"; compact: true; iconName: "bolt"; text: "Registro rápido"
            onActivated: root.app.quickAdd()
        }

        ListView {
            id: list
            anchors { fill: parent; margins: 8 }
            clip: true
            model: Backend.txns
            cacheBuffer: 600
            reuseItems: true          // recicla filas al desplazarse en vez de crearlas/destruirlas
            pixelAligned: true
            boundsBehavior: Flickable.StopAtBounds
            // Teclado: ↑ ↓ elegir · Enter abrir · Supr borrar (con deshacer)
            keyNavigationEnabled: true
            currentIndex: -1
            highlightFollowsCurrentItem: true
            highlightMoveDuration: Theme.fast
            highlightMoveVelocity: -1
            highlight: Rectangle { radius: Theme.rSmall; color: Theme.hover; visible: list.activeFocus; border.width: 1; border.color: Theme.border }
            Keys.onReturnPressed: if (currentItem) root.app.editTxn(currentItem.tid)
            Keys.onEnterPressed: if (currentItem) root.app.editTxn(currentItem.tid)
            Keys.onDeletePressed: if (currentItem) Backend.removeTxn(currentItem.tid)
            Keys.onUpPressed: (e) => { if (currentIndex <= 0) root.focusSearch(); else decrementCurrentIndex() }
            ScrollBar.vertical: Scroll {}
            section.property: "dayLabel"
            section.delegate: Text {
                required property string section
                width: list.width
                height: 32
                leftPadding: 12
                bottomPadding: 6
                verticalAlignment: Text.AlignBottom
                text: section
                color: Theme.textFaint; font.pixelSize: 12; font.weight: Font.Medium
            }
            add: Transition {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.slow; easing.type: Theme.ease }
                NumberAnimation { property: "x"; from: -12; to: 0; duration: Theme.slow; easing.type: Theme.ease }
            }
            remove: Transition {
                NumberAnimation { property: "opacity"; to: 0; duration: Theme.med; easing.type: Theme.ease }
            }
            displaced: Transition {
                NumberAnimation { properties: "y"; duration: Theme.slow; easing.type: Theme.ease }
                NumberAnimation { property: "opacity"; to: 1; duration: Theme.med }
            }

            delegate: Rectangle {
                id: row
                required property var tid
                required property int index
                required property int kind
                required property string title
                required property string subtitle
                required property string amountText
                required property string accent
                width: list.width
                height: 52
                radius: Theme.rSmall
                color: ma.containsMouse ? Theme.hover : "transparent"
                Behavior on color { ColorAnimation { duration: Theme.fast } }

                MouseArea {
                    id: ma
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { list.currentIndex = row.index; root.app.editTxn(row.tid) }
                }
                RowLayout {
                    anchors { fill: parent; leftMargin: 12; rightMargin: 14 }
                    spacing: 12
                    Rectangle {
                        visible: !root.tight
                        width: 34; height: 34; radius: 17
                        color: Theme.hover
                        Icon {
                            anchors.centerIn: parent
                            size: 16
                            name: row.kind === 1 ? "income" : row.kind === 2 ? "transfer" : "expense"
                            color: Theme.textDim
                        }
                    }
                    Column {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        spacing: 2
                        Text { width: parent.width; text: row.title; color: Theme.text; font.pixelSize: 14; elide: Text.ElideRight }
                        Row {
                            width: parent.width
                            spacing: 6
                            Rectangle { width: 6; height: 6; radius: 3; color: row.accent; anchors.verticalCenter: parent.verticalCenter }
                            Text { width: parent.width - 12; text: row.subtitle; color: Theme.textFaint; font.pixelSize: 12; elide: Text.ElideRight }
                        }
                    }
                    Btn {
                        compact: true; variant: "ghost"; iconName: "trash"
                        opacity: ma.containsMouse || hovered ? 1 : 0
                        Behavior on opacity { OpacityAnimator { duration: Theme.fast } }
                        onActivated: Backend.removeTxn(row.tid)
                    }
                    Text {
                        text: row.amountText
                        color: row.kind === 2 ? Theme.textDim : Theme.text
                        font.pixelSize: 14; font.features: Theme.tnum
                    }
                }
            }
        }
        SmoothWheel { flickable: list }
    }
}
