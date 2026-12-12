#!/usr/bin/env python3
"""Arma packaging/windows/finanzas.ico y packaging/linux/finanzas-256.png a partir de assets/icon.svg.

Uso (desde la carpeta del proyecto, con la app compilada):
    FINANZAS_RENDER_ICON=/tmp/icono QT_QPA_PLATFORM=offscreen ./build/finanzas
    python3 tools/make_ico.py /tmp/icono
La app renderiza el SVG con Qt (mismo dibujo que en pantalla); este script solo empaqueta los PNG.
"""
import pathlib, shutil, struct, sys

src = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "icon")
root = pathlib.Path(__file__).resolve().parent.parent
sizes = [16, 24, 32, 48, 64, 128, 256]
pngs = [(s, (src / f"icon-{s}.png").read_bytes()) for s in sizes]

header = struct.pack("<HHH", 0, 1, len(pngs))
offset = 6 + 16 * len(pngs)
entries, data = b"", b""
for s, png in pngs:
    entries += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(png), offset + len(data))
    data += png
(root / "packaging/windows/finanzas.ico").write_bytes(header + entries + data)
shutil.copy(src / "icon-256.png", root / "packaging/linux/finanzas-256.png")
print("ok: finanzas.ico y finanzas-256.png")
