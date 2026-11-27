"""Portadas predeterminadas: solo la sigla de la consola sobre su color.
Genera dist/Tema/consola-<x>.png (420 x 300, se ven en la tarjeta de cada juego sin portada).
Uso: python3 scripts/arte/portadas_sigla.py"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

FUENTE = "/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf"  # OFL
SALIDA = Path("dist/Tema")
W, H, S = 420, 300, 3  # S = sobremuestreo
CONSOLAS = {  # nombre: (sigla, color arriba, color abajo)
    "gb": ("GB", (138, 168, 70), (88, 116, 40)),
    "gbc": ("GBC", (42, 186, 175), (22, 120, 128)),
    "gba": ("GBA", (122, 94, 220), (78, 56, 168)),
    "nes": ("NES", (220, 70, 80), (150, 40, 60)),
    "snes": ("SNES", (150, 120, 230), (96, 70, 170)),
    "n64": ("N64", (60, 140, 230), (30, 86, 170)),
}


def portada(sigla, arriba, abajo):
    w, h = W * S, H * S
    fondo = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(fondo)
    for y in range(h):
        t = y / (h - 1)
        d.line([(0, y), (w, y)], fill=tuple(int(arriba[i] * (1 - t) + abajo[i] * t) for i in range(3)) + (255,))
    mascara = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mascara).rounded_rectangle([0, 0, w - 1, h - 1], radius=34 * S, fill=255)
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    im.paste(fondo, (0, 0), mascara)

    tam = int(h * (0.42 if len(sigla) <= 3 else 0.34))
    f = ImageFont.truetype(FUENTE, tam)
    caja = f.getbbox(sigla)
    x = (w - (caja[2] - caja[0])) / 2 - caja[0]
    y = (h - (caja[3] - caja[1])) / 2 - caja[1]
    sombra = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(sombra).text((x, y + 6 * S), sigla, font=f, fill=(0, 0, 0, 90))
    im.alpha_composite(sombra.filter(ImageFilter.GaussianBlur(5 * S)))
    ImageDraw.Draw(im).text((x, y), sigla, font=f, fill=(255, 255, 255, 245))
    return im.resize((W, H), Image.LANCZOS)


for nombre, (sigla, arriba, abajo) in CONSOLAS.items():
    portada(sigla, arriba, abajo).save(SALIDA / f"consola-{nombre}.png", optimize=True)
print("portadas listas")
