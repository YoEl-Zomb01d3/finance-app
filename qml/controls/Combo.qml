import QtQuick
import QtQuick.Controls.Basic
import Finanzas

// Selector. model = [{id, name}]; currentId se lee y se escribe.
Column {
    id: root
    property string label: ""
    property var model: []
    property var currentId: 0
    readonly property var currentItem: cb.currentIndex >= 0 && cb.currentIndex < model.length ? model[cb.currentIndex] : null
    signal activated(var id)
    spacing: 6

    function sync() {
        for (let i = 0; i < model.length; ++i) if (model[i].id === currentId) { cb.currentIndex = i; return }
        cb.currentIndex = model.length ? 0 : -1
        if (model.length && currentId !== model[0].id) currentId = model[0].id
    }
    onModelChanged: sync()
    onCurrentIdChanged: sync()
    Component.onCompleted: sync()

    Label { visible: root.label !== ""; text: root.label }
    ComboBox {
        id: cb
        width: root.width
        implicitHeight: 38
        model: root.model
        textRole: "name"
        font.pixelSize: 14
        hoverEnabled: true
        onActivated: (i) => { root.currentId = root.model[i].id; root.activated(root.currentId) }
        contentItem: Text {
            leftPadding: 12
            rightPadding: 32
            text: cb.displayText
            font: cb.font
            color: Theme.text
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        indicator: Icon {
            name: "down"; size: 16; color: Theme.textFaint
            x: cb.width - width - 10
            y: (cb.height - height) / 2
            rotation: cb.popup.visible ? 180 : 0
            Behavior on rotation { NumberAnimation { duration: Theme.med; easing.type: Theme.ease } }
        }
        background: Rectangle {
            radius: Theme.rSmall
            color: cb.hovered ? Qt.tint(Theme.field, Theme.hover) : Theme.field
            border.color: cb.activeFocus || cb.popup.visible ? Theme.primary : Theme.border
            Behavior on border.color { ColorAnimation { duration: Theme.fast } }
        }
        delegate: ItemDelegate {
            required property var modelData
            required property int index
            width: ListView.view ? ListView.view.width : cb.width
            height: 34
            hoverEnabled: true
            highlighted: cb.highlightedIndex === index
            contentItem: Row {
                spacing: 8
                Text {
                    width: parent.width - 24
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData.name; color: Theme.text; font.pixelSize: 14; elide: Text.ElideRight
                }
                Icon { visible: index === cb.currentIndex; name: "check"; size: 15; color: Theme.primary; anchors.verticalCenter: parent.verticalCenter }
            }
            background: Rectangle {
                radius: 8
                color: parent.highlighted ? Theme.hover : "transparent"
                Behavior on color { ColorAnimation { duration: Theme.fast } }
            }
        }
        popup: Popup {
            y: cb.height + 6
            width: cb.width
            implicitHeight: Math.min(contentItem.implicitHeight + 10, 300)
            padding: 5
            transformOrigin: Item.Top
            enter: Transition {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.med; easing.type: Theme.ease }
                NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.med; easing.type: Theme.ease }
            }
            exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }
            contentItem: ListView {
                clip: true
                implicitHeight: contentHeight
                model: cb.popup.visible ? cb.delegateModel : null
                currentIndex: cb.highlightedIndex
                boundsBehavior: Flickable.StopAtBounds
                ScrollIndicator.vertical: ScrollIndicator {}
            }
            background: Surface { elevatedSurface: true; radius: 12 }
        }
    }
}
