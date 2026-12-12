#!/usr/bin/env bash
# Genera Finanzas-x86_64.AppImage (lleva Qt adentro: corre en casi cualquier distro).
# Uso: packaging/linux/appimage.sh   (desde la raíz del proyecto, con Qt >= 6.8 y cmake)
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
B="$ROOT/build-appimage"; T="$B/tools"
mkdir -p "$T"
cmake -S "$ROOT" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DFINANZAS_TESTS=OFF
cmake --build "$B"
rm -rf "$B/AppDir" && DESTDIR="$B/AppDir" cmake --install "$B"
for f in linuxdeploy-x86_64.AppImage linuxdeploy-plugin-qt-x86_64.AppImage; do
  [ -x "$T/$f" ] || { curl -fsSL -o "$T/$f" "https://github.com/linuxdeploy/${f%-x86_64.AppImage}/releases/download/continuous/$f"; chmod +x "$T/$f"; }
done
export QML_SOURCES_PATHS="$ROOT/qml" EXTRA_PLATFORM_PLUGINS="libqwayland-generic.so;libqwayland-egl.so" EXTRA_QT_MODULES="svg"
export OUTPUT="Finanzas-x86_64.AppImage"
export PATH="$T:$PATH" APPIMAGE_EXTRACT_AND_RUN=1
cd "$B"
linuxdeploy-x86_64.AppImage --appdir AppDir -d "$ROOT/packaging/linux/finanzas.desktop" \
  -i "$ROOT/packaging/linux/finanzas-256.png" --icon-filename finanzas --plugin qt
# Wayland + OpenGL: linuxdeploy-plugin-qt no copia la integración EGL del cliente Wayland;
# sin ella Qt no puede crear el contexto OpenGL en sesiones Wayland (GNOME, KDE, Hyprland…).
QT_PLUGINS="$("${QMAKE:-qmake6}" -query QT_INSTALL_PLUGINS 2>/dev/null || qmake -query QT_INSTALL_PLUGINS)"
for d in wayland-graphics-integration-client wayland-decoration-client wayland-shell-integration; do
  [ -d "$QT_PLUGINS/$d" ] && mkdir -p AppDir/usr/plugins/$d && cp -n "$QT_PLUGINS/$d"/*.so AppDir/usr/plugins/$d/
done
# Segunda pasada sin el plugin qt: solo resuelve dependencias (y RPATH) de lo copiado y crea la imagen.
linuxdeploy-x86_64.AppImage --appdir AppDir \
  --deploy-deps-only AppDir/usr/plugins/wayland-graphics-integration-client --output appimage
ls -la "$B"/*.AppImage
