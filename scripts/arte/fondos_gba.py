"""Fondos con temática de consola portátil (arte original, sin marcas ni personajes).
Uso: python3 fondos_gba.py <carpeta-Fondos>"""
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).parent))
from fondo_cartuchos import AMBAR, CIAN, MAGENTA, cartucho, degradado  # noqa: E402
from fondos_controles import acabado, estrellas, pegar, resplandor  # noqa: E402

W, H = 1920, 1080


# ------------------------------------------------------------ escena en pixeles (240 x 135, como una pantalla portátil)
def escena_pixel(w=240, h=135, semilla=4, noche=False):
    rnd = random.Random(semilla)
    im = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(im)
    cielo = [(42, 32, 92), (70, 46, 130), (132, 70, 160), (230, 110, 150), (255, 170, 120)] if not noche else \
        [(10, 10, 34), (18, 16, 52), (30, 24, 74), (52, 34, 100), (80, 50, 120)]
    banda = h * 0.6 / len(cielo)
    for i, c in enumerate(cielo):  # cielo en bandas, como paleta limitada
        d.rectangle([0, int(i * banda), w, int((i + 1) * banda) + 1], fill=c)
    if noche:
        for _ in range(60):
            d.point((rnd.randrange(w), rnd.randrange(int(h * 0.5))), fill=(230, 230, 255))
        mx, my, r = w - 40, 20, 7  # luna creciente de pixeles
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                if x * x + y * y <= r * r and (x - 3) ** 2 + (y + 1) ** 2 > (r - 1) ** 2:
                    d.point((mx + x, my + y), fill=(250, 240, 200))
    else:
        cx, cy, r = int(w * 0.7), int(h * 0.42), 18
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                if x * x + y * y <= r * r:
                    d.point((cx + x, cy + y), fill=(255, 220, 120) if y < 6 else (255, 180, 110))
    # nubes de pixeles
    for _ in range(5):
        x, y = rnd.randrange(w), rnd.randrange(8, int(h * 0.35))
        for k in range(3):
            d.rectangle([x + k * 6, y - (k % 2) * 3, x + k * 6 + 10, y + 4], fill=(255, 220, 240) if not noche else (60, 50, 110))
    # montañas lejanas y colinas
    def capa(base, amp, col, paso, fase):
        pts = [(0, h)]
        for x in range(0, w + paso, paso):
            pts.append((x, base - amp * (0.5 + 0.5 * math.sin(x * 0.05 + fase)) - rnd.randrange(3)))
        pts.append((w, h))
        d.polygon(pts, fill=col)
    capa(h * 0.62, 26, (88, 52, 140) if not noche else (34, 28, 70), 6, 0.3)
    capa(h * 0.72, 16, (60, 120, 120) if not noche else (24, 52, 64), 4, 2.0)
    capa(h * 0.82, 10, (46, 150, 100) if not noche else (20, 70, 60), 3, 4.0)
    d.rectangle([0, int(h * 0.86), w, h], fill=(36, 110, 80) if not noche else (16, 50, 44))
    # castillo de pixeles original a la izquierda
    bx, by = 34, int(h * 0.86)
    piedra = (210, 200, 230) if not noche else (90, 84, 130)
    d.rectangle([bx, by - 34, bx + 30, by], fill=piedra)
    for t in range(4):
        d.rectangle([bx + t * 8, by - 38, bx + t * 8 + 4, by - 34], fill=piedra)
    d.rectangle([bx + 11, by - 12, bx + 19, by], fill=(40, 30, 60))
    d.rectangle([bx + 6, by - 26, bx + 9, by - 22], fill=(255, 210, 90))
    d.rectangle([bx + 21, by - 26, bx + 24, by - 22], fill=(255, 210, 90))
    d.line([bx + 15, by - 38, bx + 15, by - 48], fill=(240, 240, 255))
    d.rectangle([bx + 16, by - 48, bx + 22, by - 44], fill=MAGENTA)
    # árboles de pixeles
    for x in range(90, w, 22):
        y = int(h * 0.86)
        d.rectangle([x + 3, y - 6, x + 5, y], fill=(80, 50, 40))
        d.rectangle([x, y - 14, x + 8, y - 6], fill=(30, 120, 70) if not noche else (14, 60, 44))
        d.rectangle([x + 2, y - 18, x + 6, y - 14], fill=(40, 150, 80) if not noche else (18, 76, 52))
    # monedas/gemas flotando
    for x in range(140, 220, 16):
        d.rectangle([x, int(h * 0.62), x + 3, int(h * 0.62) + 5], fill=AMBAR)
    return im


def fondo_pradera(salida):
    escena_pixel().resize((W, H), Image.NEAREST).save(salida, optimize=True)


def fondo_pradera_noche(salida):
    escena_pixel(semilla=8, noche=True).resize((W, H), Image.NEAREST).save(salida, optimize=True)


# ------------------------------------------------------------ portátil gigante
def portatil_grande(ancho, pantalla_img):
    s = 2
    w, h = ancho * s, int(ancho * 0.46) * s
    im = Image.new("RGBA", (w, h + 40 * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cuerpo = (150, 96, 255)
    oscuro = (104, 62, 200)
    d.rounded_rectangle([0, 14 * s, w, h + 14 * s], radius=h * 0.32, fill=oscuro + (255,))
    d.rounded_rectangle([0, 0, w, h], radius=h * 0.32, fill=cuerpo + (255,))
    d.rounded_rectangle([w * 0.05, h * 0.05, w * 0.95, h * 0.22], radius=h * 0.1, fill=(255, 255, 255, 40))
    # marco y pantalla
    bx0, by0, bx1, by1 = w * 0.27, h * 0.1, w * 0.73, h * 0.86
    d.rounded_rectangle([bx0, by0, bx1, by1], radius=h * 0.05, fill=(28, 24, 44, 255))
    sx0, sy0, sx1, sy1 = int(bx0 + w * 0.025), int(by0 + h * 0.07), int(bx1 - w * 0.025), int(by1 - h * 0.07)
    p = pantalla_img.resize((sx1 - sx0, sy1 - sy0), Image.NEAREST)
    im.paste(p, (sx0, sy0))
    # cruceta
    cx, cy, a, l = w * 0.13, h * 0.48, h * 0.06, h * 0.17
    d.rounded_rectangle([cx - l, cy - a, cx + l, cy + a], radius=a * 0.4, fill=(36, 30, 60, 255))
    d.rounded_rectangle([cx - a, cy - l, cx + a, cy + l], radius=a * 0.4, fill=(36, 30, 60, 255))
    for bx, by in [(w * 0.85, h * 0.4), (w * 0.91, h * 0.54)]:
        r = h * 0.08
        d.ellipse([bx - r, by - r, bx + r, by + r], fill=AMBAR + (255,))
        d.ellipse([bx - r * 0.5, by - r * 0.7, bx + r * 0.1, by - r * 0.2], fill=(255, 255, 255, 110))
    for i in range(2):
        y = h * 0.78 - i * h * 0.09
        d.rounded_rectangle([w * 0.1, y - h * 0.02, w * 0.17, y + h * 0.02], radius=h * 0.02, fill=(36, 30, 60, 220))
    return im.resize((im.width // s, im.height // s), Image.LANCZOS)


def fondo_portatil(salida):
    im = degradado(W, H, (24, 14, 54), (8, 6, 20)).convert("RGBA")
    im = resplandor(im, [([W * 0.4, H * 0.2, W * 1.2, H * 1.2], (150, 96, 255, 90)),
                         ([W * 0.7, H * 0.5, W * 1.1, H * 1.0], CIAN + (50,))])
    im = estrellas(im, 180, 21)
    p = portatil_grande(1180, escena_pixel(semilla=5))
    p = p.rotate(-8, resample=Image.BICUBIC, expand=True)
    im = pegar(im, p, 1330, 640)
    for n, (x, y, a, ang) in enumerate([(560, 960, 230, 14), (1820, 180, 200, -12)]):
        im = pegar(im, cartucho(a, [(226, 70, 140), (36, 170, 190)][n], n + 1,
                                *[((255, 120, 180), (110, 60, 200)), ((70, 200, 255), (40, 70, 180))][n]), x, y, 0, ang)
    acabado(im).save(salida, optimize=True)


# ------------------------------------------------------------ cable de enlace
def fondo_cable(salida):
    im = degradado(W, H, (14, 24, 48), (6, 8, 20)).convert("RGBA")
    im = resplandor(im, [([W * 0.3, H * 0.4, W * 1.1, H * 1.2], CIAN + (60,)),
                         ([W * 0.6, -H * 0.2, W * 1.2, H * 0.5], MAGENTA + (50,))])
    im = estrellas(im, 160, 33)
    izq = portatil_grande(620, escena_pixel(semilla=2)).rotate(10, resample=Image.BICUBIC, expand=True)
    der = portatil_grande(620, escena_pixel(semilla=9, noche=True)).rotate(-14, resample=Image.BICUBIC, expand=True)
    # cable con curva entre ambas
    cable = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(cable)
    p0, p1, p2, p3 = (1020, 540), (1080, 1000), (1480, 60), (1560, 420)
    pts = []
    for i in range(121):
        t = i / 120
        x = (1 - t) ** 3 * p0[0] + 3 * (1 - t) ** 2 * t * p1[0] + 3 * (1 - t) * t ** 2 * p2[0] + t ** 3 * p3[0]
        y = (1 - t) ** 3 * p0[1] + 3 * (1 - t) ** 2 * t * p1[1] + 3 * (1 - t) * t ** 2 * p2[1] + t ** 3 * p3[1]
        pts.append((x, y))
    d.line(pts, fill=(70, 60, 110, 255), width=22, joint="curve")
    d.line(pts, fill=(140, 120, 200, 255), width=8, joint="curve")
    im = Image.alpha_composite(im, cable.filter(ImageFilter.GaussianBlur(8)))
    im = Image.alpha_composite(im, cable)
    im = pegar(im, izq, 860, 640)
    im = pegar(im, der, 1640, 330)
    # destellos de datos sobre el cable
    luz = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(luz)
    for k in range(10, 120, 14):
        x, y = pts[k]
        d.rectangle([x - 6, y - 6, x + 6, y + 6], fill=AMBAR + (255,))
    im = Image.alpha_composite(im, luz.filter(ImageFilter.GaussianBlur(6)))
    im = Image.alpha_composite(im, luz)
    acabado(im).save(salida, optimize=True)


# ------------------------------------------------------------ circuito
def fondo_circuito(salida):
    rnd = random.Random(42)
    im = degradado(W, H, (20, 10, 44), (8, 4, 18)).convert("RGBA")
    pistas = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(pistas)
    color = (150, 96, 255)
    for _ in range(90):  # pistas en ángulos de 45° como una placa
        x, y = rnd.randrange(W), rnd.randrange(H)
        for _ in range(rnd.randint(3, 7)):
            dx, dy = rnd.choice([(1, 0), (0, 1), (1, 1), (1, -1), (-1, 0), (0, -1)])
            largo = rnd.randint(40, 200)
            nx, ny = x + dx * largo, y + dy * largo
            d.line([x, y, nx, ny], fill=color + (120,), width=4)
            x, y = nx, ny
        d.ellipse([x - 7, y - 7, x + 7, y + 7], outline=CIAN + (200,), width=3)
    im = Image.alpha_composite(im, pistas.filter(ImageFilter.GaussianBlur(5)))
    im = Image.alpha_composite(im, pistas)
    chips = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(chips)
    for x, y, w, h in [(1250, 380, 300, 220), (1580, 720, 200, 160), (980, 760, 180, 130), (1700, 160, 160, 120)]:
        d.rounded_rectangle([x, y, x + w, y + h], radius=12, fill=(28, 22, 44, 255), outline=(90, 70, 150, 255), width=3)
        for i in range(6, w - 6, 18):
            d.rectangle([x + i, y - 14, x + i + 8, y], fill=(200, 200, 215, 255))
            d.rectangle([x + i, y + h, x + i + 8, y + h + 14], fill=(200, 200, 215, 255))
        d.ellipse([x + 14, y + 14, x + 26, y + 26], fill=(60, 50, 90, 255))
    im = Image.alpha_composite(im, chips)
    # conector dorado de cartucho abajo
    con = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(con)
    for i in range(32):
        x = 700 + i * 36
        d.rounded_rectangle([x, H - 120, x + 22, H - 20], radius=6, fill=AMBAR + (255,))
    im = Image.alpha_composite(im, con.filter(ImageFilter.GaussianBlur(12)))
    im = Image.alpha_composite(im, con)
    im = pegar(im, cartucho(420, (40, 40, 52), 2, (255, 210, 110), (240, 90, 90)), 1400, 560, 0, -6)
    acabado(im).save(salida, optimize=True)


if __name__ == "__main__":
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    fondo_pradera(out / "Pixel Pradera.png")
    fondo_pradera_noche(out / "Pixel Noche.png")
    fondo_portatil(out / "Portátil Gigante.png")
    fondo_cable(out / "Cable de Enlace.png")
    fondo_circuito(out / "Circuito.png")
