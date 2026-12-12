import QtQuick
import QtQuick.Shapes
import Finanzas

// Íconos vectoriales de trazo (viewBox 24×24), centrados exactamente en su caja.
Item {
    id: root
    property string name: "home"
    property color color: Theme.text
    property real size: 18
    property real stroke: 1.75
    implicitWidth: size
    implicitHeight: size

    readonly property var paths: ({
        home: "M4 10.5 12 4l8 6.5V19a1 1 0 0 1-1 1h-4.5v-5.5h-5V20H5a1 1 0 0 1-1-1z",
        list: "M9 6.5h11M9 12h11M9 17.5h11M4.5 6.5h.01M4.5 12h.01M4.5 17.5h.01",
        wallet: "M4 7.5A1.5 1.5 0 0 1 5.5 6H18v3M4 7.5V17a1.5 1.5 0 0 0 1.5 1.5H20V9H5.5A1.5 1.5 0 0 1 4 7.5zM16 13.75h.01",
        calendar: "M5 6h14v14H5zM5 10h14M9 4v4M15 4v4",
        sliders: "M5 7h8M17 7h2M5 12h2M11 12h8M5 17h10M19 17h0M15 5v4M9 10v4M17 15v4",
        plus: "M12 6v12M6 12h12",
        users: "M9 11a3.5 3.5 0 1 0 0-7 3.5 3.5 0 1 0 0 7zM3 20c0-3.3 2.7-5.5 6-5.5s6 2.2 6 5.5M16 4.3a3.5 3.5 0 0 1 0 6.4M18 14.8c1.8.7 3 2.6 3 5.2",
        pin: "M9 4h6l-1 6 3 3H7l3-3zM12 13v7",
        keyboard: "M3.5 7h17v10h-17zM7 10.5h.01M10 10.5h.01M13 10.5h.01M16 10.5h.01M8 14h8",
        export: "M12 4v11M8 8l4-4 4 4M5 14v5h14v-5",
        bolt: "M13 4 6 13.5h5.5L11 20l7-9.5h-5.5z",
        left: "M14.5 7 9.5 12l5 5",
        right: "M9.5 7l5 5-5 5",
        down: "M8 10l4 4 4-4",
        moon: "M19 14.2A7 7 0 0 1 9.8 5 7 7 0 1 0 19 14.2z",
        sun: "M12 9a3 3 0 1 0 0 6 3 3 0 1 0 0-6zM12 4v1.5M12 18.5V20M6.3 6.3l1.1 1.1M16.6 16.6l1.1 1.1M4 12h1.5M18.5 12H20M6.3 17.7l1.1-1.1M16.6 7.4l1.1-1.1",
        trash: "M5 7.5h14M10 7.5V5.5h4v2M7 7.5l.8 11h8.4l.8-11",
        check: "M6 12.5l4 4 8-9",
        edit: "M5 19h3.5L18 9.5 14.5 6 5 15.5zM12.5 8l3.5 3.5",
        transfer: "M5 9h13l-3.5-3.5M19 15H6l3.5 3.5",
        income: "M12 18V6M7 11l5-5 5 5",
        expense: "M12 6v12M7 13l5 5 5-5",
        search: "M11 5a6 6 0 1 0 0 12 6 6 0 1 0 0-12zM19 19l-3.5-3.5",
        card: "M4 6.5h16v11H4zM4 10h16M7.5 14.5h3",
        x: "M7 7l10 10M17 7 7 17",
        bag: "M6 9h12l-.9 10H6.9zM9.5 9V7.5a2.5 2.5 0 0 1 5 0V9",
        target: "M12 4a8 8 0 1 0 0 16 8 8 0 1 0 0-16zM12 9a3 3 0 1 0 0 6 3 3 0 1 0 0-6z",
        save: "M12 5v10M8 11l4 4 4-4M6 19h12",
        undo: "M9 8 5 12l4 4M5 12h9a5 5 0 0 1 0 10h-1"
    })

    Shape {
        width: 24
        height: 24
        x: (root.width - 24) / 2
        y: (root.height - 24) / 2
        scale: root.size / 24
        transformOrigin: Item.Center
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: root.color
            strokeWidth: root.stroke * 24 / root.size
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.paths[root.name] || "" }
        }
    }
}
