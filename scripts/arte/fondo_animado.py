"""Fondo animado original: noche en pixel art con estrellas que titilan y una estrella fugaz.
Uso: python3 fondo_animado.py <salida.gif>"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).parent))
from fondos_gba import escena_pixel  # noqa: E402

W, H, ESCALA, CUADROS = 240, 135, 4, 32
random.seed(12)
base = escena_pixel(W, H, semilla=8, noche=True)
estrellas = [(random.randrange(W), random.randrange(int(H * 0.5)), random.random() * 6.28) for _ in range(40)]
cuadros = []
for k in range(CUADROS):
    im = base.copy()
    d = ImageDraw.Draw(im)
    for x, y, fase in estrellas:  # titilan con distinta fase
        import math
        b = 0.5 + 0.5 * math.sin(k / CUADROS * 6.28 * 2 + fase)
        if b > 0.35:
            c = int(150 + 105 * b)
            d.point((x, y), fill=(c, c, 255))
            if b > 0.85:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    d.point((x + dx, y + dy), fill=(120, 120, 200))
    t = k / CUADROS  # estrella fugaz cruzando en la primera mitad
    if t < 0.5:
        sx, sy = int(30 + t * 2 * 150), int(8 + t * 2 * 40)
        for i in range(10):
            a = 255 - i * 24
            d.point((sx - i, sy - i // 3), fill=(a, a, 255))
    cuadros.append(im.resize((W * ESCALA, H * ESCALA), Image.NEAREST).convert("P", palette=Image.ADAPTIVE, colors=64))
cuadros[0].save(sys.argv[1], save_all=True, append_images=cuadros[1:], duration=90, loop=0, optimize=True)
