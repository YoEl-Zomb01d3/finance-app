import QtQuick
import Finanzas

// Control segmentado; el indicador se desliza entre opciones.
Rectangle {
    id: root
    property var options: []
    property int current: 0
    signal picked(int index)
    implicitHeight: 38
    implicitWidth: 280
    radius: height / 2
    color: Theme.track

    readonly property real segW: (width - 6) / Math.max(1, options.length)
    Rectangle {
        x: 3 + root.current * root.segW
        y: 3
        width: root.segW
        height: root.height - 6
        radius: height / 2
        color: Theme.ink
        Behavior on x { XAnimator { duration: Theme.slow; easing.type: Theme.ease } }
    }
    Row {
        x: 3; y: 3
        Repeater {
            model: root.options
            delegate: Item {
                id: seg
                required property string modelData
                required property int index
                width: root.segW
                height: root.height - 6
                Text {
                    anchors.centerIn: parent
                    text: seg.modelData
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: seg.index === root.current ? Theme.inkText : (ma.containsMouse ? Theme.text : Theme.textDim)
                    Behavior on color { ColorAnimation { duration: Theme.fast } }
                }
                MouseArea {
                    id: ma
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { root.current = seg.index; root.picked(seg.index) }
                }
            }
        }
    }
}
