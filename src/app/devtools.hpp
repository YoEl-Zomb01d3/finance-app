// Herramientas solo para desarrollo (inactivas salvo que se pidan por variable de entorno).
#pragma once
class QQmlApplicationEngine;

namespace devtools {
// FINANZAS_SHOTS=carpeta  → guarda una captura de cada página y de dos diálogos, y sale.
// FINANZAS_SHOTS_H=alto   → alto de la ventana para las capturas.
// FINANZAS_SHOTS_W=ancho  → ancho de la ventana (para probar el diseño responsivo).
void installScreenshots(QQmlApplicationEngine& engine);

// FINANZAS_SELFTEST=1 (con FINANZAS_DB apuntando a una base de PRUEBA):
// ejercita cada acción del backend (válida e inválida), recorre todas las páginas en 3 anchos,
// abre todos los diálogos en ambos temas y sale con código 0 solo si no hubo fallas ni avisos de QML.
bool selfTestRequested();
void captureMessages();                       // llamar ANTES de cargar el QML
void installSelfTest(QQmlApplicationEngine& engine);

// FINANZAS_RENDER_ICON=carpeta → guarda el ícono de la app en PNG (16…256 px) y sale.
bool renderIcon();
}
