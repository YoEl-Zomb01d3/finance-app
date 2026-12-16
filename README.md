<div align="center">

<img src="assets/icon.svg" width="88" alt="Finanzas">

# Finanzas

**App de escritorio para finanzas personales que responde una pregunta: ¿cuánto puedo gastar este mes?**

C++23 · Qt 6 Quick/QML · SQLite · 100 % local, sin cuentas ni nube

[![build](https://github.com/YoEl-Zomb01d3/finance-app/actions/workflows/build.yml/badge.svg)](https://github.com/YoEl-Zomb01d3/finance-app/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/YoEl-Zomb01d3/finance-app?label=versión)](https://github.com/YoEl-Zomb01d3/finance-app/releases/latest)
![plataformas](https://img.shields.io/badge/Linux%20%7C%20Windows-x86__64-2F5BEA)
[![licencia](https://img.shields.io/badge/licencia-MIT-F4C531)](LICENSE)

<img src="docs/screenshots/resumen-oscuro.png" width="880" alt="Resumen">

</div>

---

## ¿Qué es Finanzas?

La mayoría de apps de gastos te dicen **en qué gastaste**. Finanzas te dice **cuánto te queda para gastar**,
hoy y en lo que resta del mes, sin que tengas que hacer cuentas.

Para eso le cuentas una sola vez lo que ya sabes de tu mes: cuánto cobras, qué pagas siempre (alquiler,
servicios, suscripciones), las cuotas de tu tarjeta y lo que quieres ahorrar. Con eso la app separa lo que
ya está comprometido de lo que de verdad es tuyo para gastar, y lo reparte entre los días que faltan.

**Cómo se usa en el día a día:**

1. **Anotas un gasto en segundos.** Pulsas `Ctrl+K` y escribes como hablas: `35.50 almuerzo efectivo ayer`.
   La app entiende el monto, la cuenta, la categoría y la fecha.
2. **Miras la pantalla principal.** Ves cuánto puedes gastar hoy, cuánto te queda en el mes y si vas al
   ritmo correcto o te estás pasando.
3. **Antes de una compra grande, preguntas "¿me alcanza?".** El simulador te muestra cómo quedarían tus
   próximos meses si pagas de una vez, si ahorras primero o si lo haces en cuotas.

**Para quién es:** para quien quiere controlar su plata sin hojas de cálculo, sin crear cuentas y sin
subir sus datos a ningún servidor. Todo queda guardado en tu computadora.

## Contenido

- [¿Qué es Finanzas?](#qué-es-finanzas)
- [Características](#características)
- [Instalación](#instalación)
  - [Windows](#windows-1011)
  - [Linux, cualquier distro (curl)](#linux-cualquier-distro-una-línea)
  - [AppImage](#appimage)
  - [Fedora / Nobara](#fedora--nobara)
  - [Arch / CachyOS / EndeavourOS / Manjaro](#arch-linux--cachyos--endeavouros--manjaro)
  - [Ubuntu / Linux Mint / Debian / Pop!_OS](#ubuntu--linux-mint--debian--pop_os)
  - [Compilar desde el código](#compilar-desde-el-código)
- [Privacidad y seguridad](#privacidad-y-seguridad)
- [Arquitectura](#arquitectura)
- [Modelo de datos](#modelo-de-datos)
- [Motor de cálculo](#motor-de-cálculo)
- [Rendimiento](#rendimiento)
- [Desarrollo](#desarrollo)
- [Publicar una versión](#publicar-una-versión)
- [Atajos de teclado](#atajos-de-teclado)
- [Licencia](#licencia)

## Características

| | |
|---|---|
| **Puedes gastar** | Lo que te queda libre este mes después de tus pagos fijos, cuotas, compras planificadas y ahorro, menos lo que ya gastaste. También cuánto te toca por día y cuántos días faltan. |
| **Ritmo** | A partir del día 3, te avisa cómo terminarías el mes si sigues gastando igual que hasta ahora. |
| **Gasto diario** | Un calendario con un cuadro por día, más oscuro cuanto más gastaste. Muestra tu promedio, tu día más caro y los días en que no gastaste nada. |
| **Categorías** | En qué se va tu plata (comida, transporte…), en porcentajes. Puedes ponerle un tope a cada una. |
| **Próximos 12 meses** | Cuánto tendrás libre cada mes del próximo año, contando tus pagos fijos, cuotas y compras planificadas. |
| **Tarjetas de crédito** | Cada compra cuenta en el mes en que la haces, no cuando pagas la tarjeta. Ves tu deuda, la línea disponible, las fechas de cierre y de pago, y cuánto pagarás. |
| **Planificar** | El simulador "¿me alcanza?": compara pagar algo de una vez, ahorrar unos meses antes o pagarlo en 3, 6 o 12 cuotas. |
| **Préstamos** | Lo que te deben y lo que debes, persona por persona, con abonos y fechas límite. No se mezclan con tus gastos. |
| **Registro rápido** | `Ctrl+K` y escribes `35.50 almuerzo efectivo ayer`. La app reconoce el monto, la cuenta, la categoría y la fecha, y recuerda lo que más registras para que lo repitas con `Alt+1…9`. |
| **Otros** | Deshacer, búsqueda, exportar a Excel (CSV), copia de seguridad con la app abierta, tema oscuro o claro, y se adapta a cualquier tamaño de pantalla. |

<table>
<tr>
<td><img src="docs/screenshots/cuentas.png" alt="Cuentas"></td>
<td><img src="docs/screenshots/prestamos.png" alt="Préstamos"></td>
</tr>
<tr>
<td><img src="docs/screenshots/movimientos.png" alt="Movimientos"></td>
<td><img src="docs/screenshots/resumen-claro.png" alt="Tema claro"></td>
</tr>
</table>

## Instalación

Todos los binarios se compilan en GitHub Actions a partir de este código y se publican en
**[Releases](https://github.com/YoEl-Zomb01d3/finance-app/releases/latest)** junto con `SHA256SUMS.txt`.

| Sistema | Paquete | Qt |
|---|---|---|
| Windows 10/11 x64 | `Finanzas-X.Y.Z-win64.exe` (instalador) o `.zip` (portable) | incluido |
| Cualquier Linux x86_64 (glibc ≥ 2.35) | `Finanzas-x86_64.AppImage` / `install.sh` | incluido |
| Fedora 41+ | `finanzas-X.Y.Z-1.x86_64.rpm` | del sistema (≥ 6.8) |
| Arch y derivadas | `packaging/arch/PKGBUILD` | del sistema |

### Windows 10/11

1. Descarga **`Finanzas-X.Y.Z-win64.exe`** desde [Releases](https://github.com/YoEl-Zomb01d3/finance-app/releases/latest) y ejecútalo.
2. Crea accesos en el menú Inicio y el escritorio. Se desinstala desde *Configuración → Aplicaciones*.

El instalador no está firmado con un certificado de pago, así que SmartScreen puede mostrar
*"Windows protegió tu PC"* → **Más información → Ejecutar de todas formas**. Verifica el hash si quieres:

```powershell
Get-FileHash .\Finanzas-1.2.0-win64.exe -Algorithm SHA256   # compáralo con SHA256SUMS.txt
```

¿Sin permisos de administrador? Usa el **`.zip` portable**: descomprime y abre `bin\finanzas.exe`.

### Linux, cualquier distro (una línea)

```bash
curl -fsSL https://raw.githubusercontent.com/YoEl-Zomb01d3/finance-app/main/install.sh | sh
```

Sin `sudo`. Descarga el AppImage más reciente y comprueba que coincida con `SHA256SUMS.txt`; si no
coincide, no instala nada. Luego lo extrae en `~/.local/share/finanzas` (no necesita FUSE) y crea el
comando `finanzas`, el ícono y la entrada del menú. Para actualizar, vuelve a ejecutarlo.

```bash
curl -fsSL https://raw.githubusercontent.com/YoEl-Zomb01d3/finance-app/main/install.sh | sh -s -- --uninstall
```

Desinstalar no borra tus datos. Si prefieres leer el script antes de ejecutarlo:
`curl -fsSLO …/install.sh && less install.sh && sh install.sh`.

### AppImage

```bash
chmod +x Finanzas-x86_64.AppImage
./Finanzas-x86_64.AppImage
```

Si da error de FUSE: instala `fuse2` (Arch) / `fuse-libs` (Fedora) / `libfuse2t64` (Ubuntu 24.04+, Mint 22) /
`libfuse2` (Ubuntu 22.04, Mint 21), o ejecútalo con `--appimage-extract-and-run`.

### Fedora / Nobara

```bash
sudo dnf install https://github.com/YoEl-Zomb01d3/finance-app/releases/download/v1.2.0/finanzas-1.2.0-1.x86_64.rpm
```

Usa el Qt de Fedora (`qt6-qtbase-gui`, `qt6-qtdeclarative`): el paquete pesa ~1.5 MB.
Desinstalar: `sudo dnf remove finanzas`.

### Arch Linux / CachyOS / EndeavourOS / Manjaro

```bash
git clone https://github.com/YoEl-Zomb01d3/finance-app.git
cd finance-app/packaging/arch
makepkg -si
```

Compila con el Qt 6 del sistema, ejecuta las pruebas (`check()`) e instala con pacman. En CachyOS
se aprovechan sus paquetes optimizados (x86-64-v3/v4). Desinstalar: `sudo pacman -R finanzas`.
Alternativa sin compilar: el [instalador curl](#linux-cualquier-distro-una-línea).

### Ubuntu / Linux Mint / Debian / Pop!_OS

Sus repositorios traen Qt 6.4 (Ubuntu 24.04, Mint 22, Debian 12) y la app requiere **Qt ≥ 6.8**, así que
lo recomendado es el **[instalador curl](#linux-cualquier-distro-una-línea)** o el **AppImage**, que
llevan Qt dentro. Funciona en Ubuntu 22.04+, Mint 21+, Debian 12+, Pop!_OS 22.04+, Zorin 17+, elementary 7+.

### Compilar desde el código

Requisitos: CMake ≥ 3.24, Ninja, compilador C++23 (GCC ≥ 12, Clang ≥ 16, MSVC 2022) y Qt ≥ 6.8
(módulos Gui, Quick, QuickControls2; `qtsvg` para el ícono de la ventana). SQLite viene incluido.

| Distro | Dependencias |
|---|---|
| Fedora | `sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg` |
| Arch / CachyOS | `sudo pacman -S --needed cmake ninja gcc qt6-base qt6-declarative qt6-svg` |
| openSUSE Tumbleweed | `sudo zypper in cmake ninja gcc-c++ qt6-base-devel qt6-declarative-devel qt6-svg` |
| Ubuntu / Mint / Debian | Qt ≥ 6.8 con el [instalador oficial](https://www.qt.io/download-qt-installer-oss) o [`aqtinstall`](https://github.com/miurahr/aqtinstall), y `sudo apt install cmake ninja-build g++` |
| Windows | Qt 6.8+ (MSVC 2022 64-bit) desde el instalador de Qt + Visual Studio 2022 |

```bash
git clone https://github.com/YoEl-Zomb01d3/finance-app.git && cd finance-app
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure     # pruebas del núcleo
./build/finanzas
sudo cmake --install build                     # opcional: /usr/local/bin + .desktop + ícono
```

Paquetes locales: `cd build && cpack` genera RPM en Linux, y NSIS + ZIP en Windows.
AppImage local: `packaging/linux/appimage.sh` (descarga `linuxdeploy`).

## Privacidad y seguridad

- **Tus datos nunca salen de tu PC.** La app no tiene código de red: ni telemetría, ni cuentas, ni sincronización.
- La base es un único archivo SQLite:

  | Sistema | Ruta |
  |---|---|
  | Linux | `~/.local/share/Finanzas/Finanzas/finanzas.db` |
  | Windows | `%APPDATA%\Finanzas\Finanzas\finanzas.db` |

- En Linux el archivo se crea con permisos **`0600`**: solo tu usuario puede leerlo.
- **El repositorio no contiene datos personales**: `.gitignore` excluye `*.db`, `*.db-wal`, `*.db-shm`, `*.sqlite*` y `*.csv`. Las capturas usan datos ficticios.
- Para protegerlo en reposo, usa el cifrado de disco del sistema (LUKS en Linux, BitLocker en Windows).
- **Copia de seguridad:** *Ajustes → Crear copia de seguridad* usa la API `sqlite3_backup`, así que es consistente aunque la app esté abierta.
- Para usar otra base: `FINANZAS_DB=/ruta/otra.db finanzas`.
- Escritura atómica: WAL + `synchronous=NORMAL`. Un corte de luz puede perder como mucho la última transacción, nunca corromper el archivo.
- Para reportar un problema de seguridad, abre un issue sin adjuntar tu base de datos.

## Arquitectura

```
┌────────────────────────── qml/ (Qt Quick, solo presentación) ──────────────────────────┐
│ Main · pages/ · dialogs/ · theme/ · controls/ · layout/ · display/                     │
└───────────────────────────────────────────┬────────────────────────────────────────────┘
                         propiedades con NOTIFY separados, Q_INVOKABLE
┌────────────────────────── src/app/ (puente Qt) ───────────────────────────────────────┐
│ Backend (QML_SINGLETON) · TxnModel (QAbstractListModel) · format · devtools            │
└───────────────────────────────────────────┬────────────────────────────────────────────┘
                                   C++ puro, sin Qt
┌────────────────────────── src/core/ (lógica, probada) ────────────────────────────────┐
│ Store (SQLite + caché en memoria) · Engine · loans · quick · text · types              │
└───────────────────────────────────────────┬────────────────────────────────────────────┘
                         third_party/sqlite (amalgamation, estática)
```

Reglas: el núcleo no conoce Qt, la interfaz no calcula dinero, y cada archivo tiene una sola responsabilidad.

```
src/core/
  types.hpp          Money (int64 céntimos), Day (int32 días desde 1970), YM (año*12+mes), entidades
  store.hpp/.cpp     SQLite: carga a vectores, sentencias preparadas en caché, migraciones, backup
  engine.hpp/.cpp    Plan mensual, proyección, tarjetas, simulador, ritmo — una sola pasada
  loans.hpp/.cpp     Estado de préstamos derivado de movimientos enlazados
  quick.hpp/.cpp     Parser de registro rápido + detección de frecuentes
  text.hpp/.cpp      Dinero ↔ texto, normalización (sin tildes, minúsculas)
src/app/
  main.cpp           Arranque: fuentes, ruta de la base, motor QML
  backend*.cpp       Estado (mes, filtros, tema), vistas (core → QVariant) y acciones
  txnmodel.*         Modelo de lista con actualización por diferencias y reciclaje de filas
  devtools.*         Autoprueba, capturas y renderizado del ícono (activados por variables de entorno)
qml/
  theme/             Theme (tokens de color, tipografía, tiempos, breakpoints) · Hotkeys
  controls/ layout/ display/   Componentes base (Btn, Field, Tile, BigMoney, Sheet, …)
  pages/ dialogs/    Pantallas
tests/core_test.cpp  Pruebas del núcleo (sin framework, sin Qt)
packaging/           .desktop, íconos, AppImage, NSIS, PKGBUILD
```

Para agregar una función: lógica en `src/core` (con su prueba), luego exponerla en `backend_actions.cpp`
o `backend_views.cpp`, y mostrarla con un componente en `qml/`. Todo archivo QML nuevo va en
`QML_FILES` de `CMakeLists.txt`.

## Modelo de datos

SQLite, versión de esquema en `PRAGMA user_version` (actual: **5**). Las migraciones son incrementales
y transaccionales (`Store::migrate`).

| Tabla | Contenido |
|---|---|
| `meta` | Clave/valor: tema, meta de ahorro, atajos fijados (`WITHOUT ROWID`) |
| `account` | Débito, efectivo, crédito (límite, día de cierre y vencimiento) o restringida (CTS); color, saldo inicial |
| `category` | Gasto o ingreso, tope mensual opcional |
| `recurring` | Fijos: monto, día, máscara de meses (bits), rango `start_ym`–`end_ym`, ingreso pasivo |
| `planned` | Compras planificadas: mes objetivo, modo (de golpe / ahorrar / cuotas) |
| `txn` | Gasto, ingreso o transferencia; cuotas; enlaces opcionales a fijo y préstamo (`ON DELETE CASCADE`) |
| `loan` | Persona, prestado o recibido, saldo previo, fecha y vencimiento |

Índices: `txn(date DESC, id DESC)` y un índice parcial `txn(loan_id) WHERE loan_id IS NOT NULL`.

Pragmas: `journal_mode=WAL`, `auto_vacuum=INCREMENTAL`, `journal_size_limit=1 MB`,
`wal_autocheckpoint=256`, `foreign_keys=ON`. Una base con un año de uso pesa ~50–100 KB.

Montos en **céntimos `int64`**, nunca `double`; fechas en **días enteros**. La aritmética es exacta y sin
conversiones de zona horaria.

## Motor de cálculo

```
Libre(mes) = ingresos fijos + pasivos + otros ingresos
           − gastos fijos − cuotas del mes − compras planificadas del mes
           − reserva para compras futuras − meta de ahorro
Queda(mes) = Libre(mes) − gasto variable del mes
Por día    = Queda / días restantes
```

- **Criterio devengado:** un gasto cuenta en el mes en que se hace, sin importar el medio de pago.
  Una compra en N cuotas imputa una cuota por mes. Pagar la tarjeta es una transferencia, no un gasto,
  así nada se cuenta dos veces.
- **Préstamos:** mueven saldos pero se excluyen de gastos e ingresos (`txn.loan_id`).
- **Ritmo:** con 3 o más días transcurridos, `gasto_variable / días × días_del_mes` da la proyección de fin de mes.
- `Engine::plan` recorre los movimientos **una sola vez** para toda la ventana de 13 meses: O(n + meses).

## Rendimiento

Presupuesto: **ninguna interacción puede tardar más de 100 ms**. Lo verifica la autoprueba, que falla si
algún paso lo supera. Mediciones en un portátil con Fedora, Release + LTO:

| Métrica | Resultado |
|---|---|
| Arranque hasta el primer cuadro | ~150 ms |
| Acción del backend (guardar, borrar, registrar…) | < 1 ms (promedio ~0.7 ms) |
| Cambio de página o apertura de diálogo hasta el cuadro dibujado | ~7 ms promedio, ~19 ms el peor |
| Binario / RPM | ~5 MB / ~1.5 MB |

Técnicas:

- **Datos en memoria:** la base se carga a vectores al abrir; cada escritura es una sentencia preparada en caché.
- **Señales de cambio granulares:** cambiar de mes no recalcula cuentas ni categorías.
- **Carga diferida:** al abrir solo se instancia la página visible. Las demás páginas y los diálogos se crean de forma asíncrona tras el primer cuadro y luego permanecen vivos, así cambiar de página no crea objetos.
- **Animaciones en el hilo de render** (`OpacityAnimator`, `XAnimator`, `YAnimator`, `ScaleAnimator`): fluyen aunque el hilo de la interfaz esté ocupado.
- **Interfaz ligera:** QML compilado (qmlcachegen), estilo `Basic`, diseño plano sin sombras ni desenfoques, filas recicladas (`reuseItems`).
- **0 % de CPU en reposo:** no hay animaciones infinitas ni temporizadores.
- **SQLite compilado a medida:** `THREADSAFE=0`, `DEFAULT_MEMSTATUS=0`, `OMIT_DEPRECATED`, `OMIT_LOAD_EXTENSION`, etc.

## Desarrollo

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
./build/core_test                                  # pruebas del núcleo
```

Herramientas integradas, activadas por variables de entorno. **Usa siempre una base de prueba**
(`FINANZAS_DB`): sin ella se abre tu base real.

| Variable | Qué hace |
|---|---|
| `FINANZAS_DB=ruta.db` | Usa otra base de datos |
| `FINANZAS_SELFTEST=1` | Autoprueba: 64 acciones válidas e inválidas, 50 pasos de interfaz (6 páginas × 3 anchos, todos los diálogos en ambos temas), mide la latencia de cada paso hasta el siguiente cuadro y falla ante cualquier aviso de QML o paso ≥ 100 ms. Sale con código 0 o 1. |
| `FINANZAS_SELFTEST_MAXMS=n` | Cambia el presupuesto de latencia (en CI, con dibujado por software) |
| `FINANZAS_SHOTS=dir` (+ `_W`, `_H`) | Guarda capturas PNG de cada página y diálogo |
| `FINANZAS_RENDER_ICON=dir` | Exporta `assets/icon.svg` a PNG de 16 a 256 px (sale antes de abrir la base) |

```bash
FINANZAS_SELFTEST=1 FINANZAS_DB=/tmp/prueba.db QT_QPA_PLATFORM=offscreen ./build/finanzas
# … Tiempo hasta el primer cuadro: promedio 6.9 ms · peor 18.6 ms
# AUTOPRUEBA OK

FINANZAS_RENDER_ICON=/tmp/icono QT_QPA_PLATFORM=offscreen ./build/finanzas
python3 tools/make_ico.py /tmp/icono               # regenera .ico (Windows) y PNG (Linux)
```

Convenciones de QML:

- Las propiedades no empiezan con `on` (chocan con los manejadores de señales).
- `font.pixelSize` debe ser entero.
- Con un Animator, el valor solo se actualiza al final; por eso se usa `visible: want || opacity > 0`.

## Publicar una versión

1. Sube `VERSION` en `CMakeLists.txt` y `pkgver` en `packaging/arch/PKGBUILD`.
2. Crea y sube el tag:
   ```bash
   git tag v1.2.0
   git push origin v1.2.0
   ```
3. El workflow [`build.yml`](.github/workflows/build.yml) compila y prueba en Ubuntu 22.04, Fedora y
   Windows. Luego publica el Release con el AppImage, el RPM, el instalador `.exe`, el `.zip` y `SHA256SUMS.txt`.

Cada push a `main` y cada pull request también compila y prueba, sin publicar nada.

## Atajos de teclado

`F1` muestra la lista completa dentro de la app.

| Atajo | Acción | Atajo | Acción |
|---|---|---|---|
| `Ctrl+K` | Registro rápido | `Ctrl+F` | Buscar movimientos |
| `Ctrl+N` / `I` / `T` | Gasto / ingreso / transferencia | `Ctrl+E` | Exportar el mes a CSV |
| `Ctrl+L` | Nuevo préstamo | `Ctrl+Z` | Deshacer |
| `Alt+←` / `Alt+→` | Mes anterior / siguiente | `Ctrl+Inicio` | Mes actual |
| `Ctrl+1…6` | Ir a una página | `Ctrl+Shift+L` | Tema claro/oscuro |
| `Alt+1…9` | Frecuente en registro rápido | `Ctrl+P` | Fijar el frecuente |

## Licencia

[MIT](LICENSE). Componentes de terceros:

- [SQLite](https://sqlite.org): dominio público.
- Fuentes [Geist y Geist Mono](https://vercel.com/font): SIL Open Font License 1.1, ver `assets/fonts/OFL.txt`.
- [Qt](https://www.qt.io): LGPL v3, enlazado dinámicamente.

La moneda (`S/`) y el formato de número son los de Perú. Cambiarlos está en `src/core/text.cpp`.
