pragma Singleton
import QtQuick

// Lista única de atajos (la usan Ajustes y la ayuda F1). Si agregas un Shortcut en Main.qml, anótalo aquí.
QtObject {
    readonly property var groups: [
        { name: "Registrar", items: [
            ["Ctrl+K", "Registro rápido"],
            ["Ctrl+N", "Nuevo gasto"],
            ["Ctrl+I", "Nuevo ingreso"],
            ["Ctrl+T", "Transferencia"],
            ["Ctrl+L", "Nuevo préstamo"]
        ] },
        { name: "Moverse", items: [
            ["Ctrl+1…6", "Ir a una página"],
            ["Alt+← / →", "Mes anterior / siguiente"],
            ["Ctrl+Inicio", "Volver al mes actual"],
            ["Ctrl+F", "Buscar movimientos"],
            ["↑ ↓ · Enter · Supr", "En la lista: elegir, abrir, borrar"]
        ] },
        { name: "Registro rápido", items: [
            ["Alt+1…9", "Usar un frecuente"],
            ["↑ ↓", "Elegir sugerencia"],
            ["Ctrl+P", "Fijar como atajo"]
        ] },
        { name: "Otros", items: [
            ["Ctrl+Z", "Deshacer borrado"],
            ["Ctrl+E", "Exportar el mes a CSV"],
            ["Ctrl+Shift+L", "Cambiar tema"],
            ["F1", "Ver atajos"],
            ["Esc", "Cerrar diálogo"]
        ] }
    ]
}
