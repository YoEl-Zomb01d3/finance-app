#!/usr/bin/env sh
# Instalador de Finanzas para cualquier Linux x86_64 (sin root).
#   curl -fsSL https://raw.githubusercontent.com/YoEl-Zomb01d3/finance-app/main/install.sh | sh
#   ... | sh -s -- --uninstall      (desinstalar; tus datos NO se borran)
# Descarga el AppImage de la última versión y lo extrae en ~/.local/share/finanzas
# (así no necesita FUSE), crea el comando `finanzas`, el ícono y la entrada del menú.
set -eu

REPO="YoEl-Zomb01d3/finance-app"
URL="https://github.com/$REPO/releases/latest/download/Finanzas-x86_64.AppImage"
SUMS="https://github.com/$REPO/releases/latest/download/SHA256SUMS.txt"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
APP="$DATA/finanzas"
BIN="$HOME/.local/bin"

say() { printf '\033[1m==>\033[0m %s\n' "$1"; }

uninstall() {
  rm -rf "$APP" "$BIN/finanzas" "$DATA/applications/finanzas.desktop" \
         "$DATA/icons/hicolor/256x256/apps/finanzas.png" "$DATA/icons/hicolor/scalable/apps/finanzas.svg"
  command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$DATA/applications" 2>/dev/null || true
  say "Finanzas desinstalada. Tus datos siguen en $DATA/Finanzas (bórralos a mano si quieres)."
}

[ "${1:-}" = "--uninstall" ] && { uninstall; exit 0; }
[ "$(uname -s)" = "Linux" ] || { echo "Solo Linux. En Windows usa el instalador .exe de Releases."; exit 1; }
[ "$(uname -m)" = "x86_64" ] || { echo "Solo x86_64 por ahora."; exit 1; }

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT INT TERM

say "Descargando la última versión…"
if command -v curl >/dev/null 2>&1; then
  curl -fL --progress-bar -o "$TMP/Finanzas.AppImage" "$URL"
  curl -fsSL -o "$TMP/SHA256SUMS.txt" "$SUMS"
else
  wget -q --show-progress -O "$TMP/Finanzas.AppImage" "$URL"
  wget -q -O "$TMP/SHA256SUMS.txt" "$SUMS"
fi

# Seguridad: no ejecutar nada que no coincida con la huella SHA-256 publicada en el Release.
say "Verificando la descarga…"
command -v sha256sum >/dev/null 2>&1 || { echo "Falta 'sha256sum' (coreutils): no se puede verificar la descarga."; exit 1; }
EXPECTED=$(awk '$2 == "Finanzas-x86_64.AppImage" || $2 == "*Finanzas-x86_64.AppImage" { print $1; exit }' "$TMP/SHA256SUMS.txt")
ACTUAL=$(sha256sum "$TMP/Finanzas.AppImage" | cut -d' ' -f1)
if [ -z "$EXPECTED" ] || [ "$EXPECTED" != "$ACTUAL" ]; then
  echo "La descarga no coincide con la huella publicada (SHA256SUMS.txt). No se instaló nada."
  exit 1
fi
chmod +x "$TMP/Finanzas.AppImage"

say "Instalando en $APP…"
( cd "$TMP" && ./Finanzas.AppImage --appimage-extract >/dev/null )
rm -rf "$APP"
mkdir -p "$DATA" "$BIN" "$DATA/applications" "$DATA/icons/hicolor/256x256/apps"
mv "$TMP/squashfs-root" "$APP"
ln -sf "$APP/AppRun" "$BIN/finanzas"
cp "$APP/finanzas.png" "$DATA/icons/hicolor/256x256/apps/finanzas.png" 2>/dev/null || true

cat > "$DATA/applications/finanzas.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=Finanzas
GenericName=Finanzas personales
Comment=Cuánto puedes gastar este mes
Exec=$BIN/finanzas
Icon=finanzas
Categories=Office;Finance;
Terminal=false
DESK
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$DATA/applications" 2>/dev/null || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -q "$DATA/icons/hicolor" 2>/dev/null || true

say "Listo. Ábrela desde el menú de aplicaciones o con: finanzas"
case ":$PATH:" in *":$BIN:"*) ;; *) echo "   (Agrega $BIN a tu PATH para usar el comando 'finanzas'.)";; esac
