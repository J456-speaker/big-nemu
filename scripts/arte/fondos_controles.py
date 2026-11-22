"""Fondos con cartuchos cuyas etiquetas muestran controles retro inventados.
Uso: python3 fondos_controles.py <carpeta-Fondos>"""
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, str(Path(__file__).parent))
from fondo_cartuchos import AMBAR, CIAN, MAGENTA, cartucho, degradado  # noqa: E402

W, H = 1920, 1080
OSCURO = (30, 26, 48)


def control(w, h, tipo, cuerpo, acento):
    """Control original dibujado en un lienzo w x h (transparente)."""
    s = 3
    W2, H2 = w * s, h * s
    im = Image.new("RGBA", (W2, H2), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    claro = tuple(min(255, c + 45) for c in cuerpo)
    if tipo == 0:  # cápsula con cruceta y dos botones
        x0, y0, x1, y1 = W2 * 0.06, H2 * 0.26, W2 * 0.94, H2 * 0.74
        d.rounded_rectangle([x0, y0, x1, y1], radius=(y1 - y0) / 2, fill=cuerpo + (255,))
        d.rounded_rectangle([x0 + W2 * 0.04, y0 + H2 * 0.03, x1 - W2 * 0.04, y0 + H2 * 0.1], radius=H2 * 0.03,
                            fill=claro + (120,))
        cx, cy, a, l = W2 * 0.25, H2 * 0.5, H2 * 0.05, H2 * 0.14
        btns = [(W2 * 0.70, H2 * 0.56), (W2 * 0.81, H2 * 0.45)]
        pills = [(W2 * 0.43, H2 * 0.58), (W2 * 0.53, H2 * 0.58)]
    elif tipo == 1:  # con empuñaduras y dos palancas
        d.ellipse([W2 * 0.04, H2 * 0.3, W2 * 0.38, H2 * 0.92], fill=cuerpo + (255,))
        d.ellipse([W2 * 0.62, H2 * 0.3, W2 * 0.96, H2 * 0.92], fill=cuerpo + (255,))
        d.rounded_rectangle([W2 * 0.12, H2 * 0.18, W2 * 0.88, H2 * 0.66], radius=H2 * 0.2, fill=cuerpo + (255,))
        cx, cy, a, l = W2 * 0.24, H2 * 0.4, H2 * 0.04, H2 * 0.11
        btns = [(W2 * 0.76, H2 * 0.30), (W2 * 0.84, H2 * 0.40), (W2 * 0.76, H2 * 0.50), (W2 * 0.68, H2 * 0.40)]
        pills = [(W2 * 0.45, H2 * 0.34), (W2 * 0.55, H2 * 0.34)]
        for px in (0.38, 0.62):  # palancas
            r = H2 * 0.08
            d.ellipse([W2 * px - r, H2 * 0.6 - r, W2 * px + r, H2 * 0.6 + r], fill=OSCURO + (255,))
            d.ellipse([W2 * px - r * 0.6, H2 * 0.6 - r * 0.6, W2 * px + r * 0.6, H2 * 0.6 + r * 0.6], fill=claro + (255,))
    else:  # ovalado con tres botones en triángulo y luz central
        d.ellipse([W2 * 0.05, H2 * 0.2, W2 * 0.95, H2 * 0.8], fill=cuerpo + (255,))
        cx, cy, a, l = W2 * 0.26, H2 * 0.5, H2 * 0.045, H2 * 0.12
        btns = [(W2 * 0.74, H2 * 0.38), (W2 * 0.66, H2 * 0.58), (W2 * 0.82, H2 * 0.58)]
        pills = []
        r = H2 * 0.04
        d.ellipse([W2 * 0.5 - r, H2 * 0.36 - r, W2 * 0.5 + r, H2 * 0.36 + r], fill=acento + (255,))
    # cruceta
    d.rounded_rectangle([cx - l, cy - a, cx + l, cy + a], radius=a * 0.4, fill=OSCURO + (255,))
    d.rounded_rectangle([cx - a, cy - l, cx + a, cy + l], radius=a * 0.4, fill=OSCURO + (255,))
    for i, (bx, by) in enumerate(btns):
        r = H2 * (0.06 if tipo != 1 else 0.045)
        col = acento if i % 2 == 0 else AMBAR
        d.ellipse([bx - r, by - r, bx + r, by + r], fill=col + (255,))
        d.ellipse([bx - r * 0.5, by - r * 0.7, bx + r * 0.1, by - r * 0.2], fill=(255, 255, 255, 90))
    for px, py in pills:
        d.rounded_rectangle([px - W2 * 0.035, py - H2 * 0.018, px + W2 * 0.035, py + H2 * 0.018], radius=H2 * 0.018,
                            fill=OSCURO + (220,))
    return im.resize((w, h), Image.LANCZOS)


CUERPOS_CONTROL = [(245, 245, 252), (60, 52, 92), (255, 196, 87), (56, 225, 255), (255, 120, 180)]


def etiqueta_control(w, h, estilo, c1, c2):
    im = degradado(w, h, c1, c2).convert("RGBA")
    d = ImageDraw.Draw(im)
    for i in range(5):  # franjas suaves de fondo
        y = h * (0.62 + i * 0.08)
        d.rectangle([0, y, w, y + h * 0.03], fill=(255, 255, 255, 40))
    cuerpo = CUERPOS_CONTROL[estilo % len(CUERPOS_CONTROL)]
    acento = MAGENTA if cuerpo != (255, 120, 180) else CIAN
    c = control(int(w * 0.86), int(h * 0.86), estilo % 3, cuerpo, acento)
    sombra = Image.new("RGBA", c.size, (0, 0, 0, 0))
    sombra.putalpha(c.split()[3].point(lambda v: v * 0.4))
    im.paste(sombra.filter(ImageFilter.GaussianBlur(3)), (int(w * 0.07) + 2, int(h * 0.07) + 4), sombra)
    im.alpha_composite(c, (int(w * 0.07), int(h * 0.07)))
    return im


CUERPOS = [(120, 92, 230), (40, 40, 52), (226, 70, 140), (36, 170, 190), (240, 175, 70), (160, 160, 175)]
ETIQUETAS = [((255, 120, 180), (110, 60, 200)), ((70, 200, 255), (40, 70, 180)), ((255, 210, 110), (240, 90, 90)),
             ((120, 240, 190), (30, 120, 140)), ((190, 140, 255), (60, 30, 110))]


def pegar(im, c, x, y, blur=0, ang=0):
    c = c.rotate(ang, resample=Image.BICUBIC, expand=True)
    sombra = Image.new("RGBA", c.size, (0, 0, 0, 0))
    sombra.putalpha(c.split()[3].point(lambda v: v * 0.55))
    capa = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    capa.paste(sombra, (x - c.width // 2 + 10, y - c.height // 2 + 18), sombra)
    im = Image.alpha_composite(im, capa.filter(ImageFilter.GaussianBlur(14 + blur)))
    cc = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    cc.paste(c, (x - c.width // 2, y - c.height // 2), c)
    if blur:
        cc = cc.filter(ImageFilter.GaussianBlur(blur))
        r, g, b, a = cc.split()
        cc = Image.merge("RGBA", (r, g, b, a.point(lambda v: int(v * 0.7))))
    return Image.alpha_composite(im, cc)


def estrellas(im, n=200, semilla=3):
    rnd = random.Random(semilla)
    est = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(est)
    for _ in range(n):
        x, y, t = rnd.randrange(W), rnd.randrange(H), rnd.choice([2, 2, 3])
        d.rectangle([x, y, x + t, y + t], fill=(240, 230, 255, rnd.randint(50, 170)))
    return Image.alpha_composite(im, est)


def acabado(im):
    velo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(velo).ellipse([-W * 0.4, -H * 0.6, W * 0.75, H * 0.75], fill=(10, 8, 22, 170))
    im = Image.alpha_composite(im, velo.filter(ImageFilter.GaussianBlur(140)))
    sc = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(sc)
    for y in range(0, H, 4):
        d.line([0, y, W, y], fill=(0, 0, 0, 22))
    return Image.alpha_composite(im, sc).convert("RGB")


def resplandor(im, elipses):
    luz = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(luz)
    for caja, color in elipses:
        d.ellipse(caja, fill=color)
    return Image.alpha_composite(im, luz.filter(ImageFilter.GaussianBlur(160)))


def fondo_controles(salida):
    im = degradado(W, H, (18, 16, 48), (8, 8, 22)).convert("RGBA")
    im = resplandor(im, [([W * 0.5, H * 0.3, W * 1.1, H * 1.1], CIAN + (55,)),
                         ([-W * 0.1, H * 0.6, W * 0.5, H * 1.3], MAGENTA + (50,))])
    im = estrellas(im)
    lugares = [(1500, 150, 220, -14, 6), (1150, 330, 160, 14, 8), (300, 900, 170, -10, 7), (880, 580, 150, 22, 9),
               (1780, 560, 190, 6, 5), (1380, 640, 360, -10, 0), (1720, 930, 310, 14, 0), (980, 910, 290, -5, 0),
               (430, 1010, 260, 18, 1), (1680, 330, 240, 20, 2)]
    for n, (x, y, a, ang, blur) in enumerate(lugares):
        c = cartucho(a, CUERPOS[n % 6], n, *ETIQUETAS[(n * 3) % 5], hacer_etiqueta=etiqueta_control)
        im = pegar(im, c, x, y, blur, ang)
    acabado(im).save(salida, optimize=True)


def fondo_mosaico(salida):
    im = degradado(W, H, (58, 22, 90), (14, 10, 34)).convert("RGBA")
    PW, PH = int(W * 1.5), int(H * 2)
    patron = Image.new("RGBA", (PW, PH), (0, 0, 0, 0))
    paso = 150
    k = 0
    for fila, y in enumerate(range(0, PH, paso)):
        for x in range(-paso, PW, paso):
            xx = x + (paso // 2 if fila % 2 else 0)
            c = control(120, 90, k % 3, (255, 255, 255), (255, 255, 255))
            r, g, b, a = c.split()
            c = Image.merge("RGBA", (r, g, b, a.point(lambda v: int(v * 0.10))))
            patron.alpha_composite(c, (xx, y))
            k += 1
    patron = patron.rotate(-12, resample=Image.BICUBIC)
    patron = patron.crop(((PW - W) // 2, (PH - H) // 2, (PW - W) // 2 + W, (PH - H) // 2 + H))
    im = Image.alpha_composite(im, patron)
    im = resplandor(im, [([W * 0.55, H * 0.25, W * 1.15, H * 1.15], MAGENTA + (80,))])
    for n, (x, y, a, ang) in enumerate([(1450, 700, 380, -8), (1760, 300, 250, 14), (1050, 960, 260, 10)]):
        c = cartucho(a, CUERPOS[(n * 2) % 6], n + 1, *ETIQUETAS[(n + 1) % 5], hacer_etiqueta=etiqueta_control)
        im = pegar(im, c, x, y, 0, ang)
    acabado(im).save(salida, optimize=True)


def fondo_arcoiris(salida):
    im = degradado(W, H, (16, 12, 38), (8, 6, 20)).convert("RGBA")
    im = estrellas(im, 160, 9)
    franjas = Image.new("RGBA", (W * 2, H * 2), (0, 0, 0, 0))
    d = ImageDraw.Draw(franjas)
    colores = [(255, 77, 166), (255, 140, 90), (255, 196, 87), (120, 240, 190), (56, 225, 255), (150, 96, 255)]
    alto = 46
    for i, col in enumerate(colores):
        y = H + i * alto
        d.rectangle([0, y, W * 2, y + alto - 6], fill=col + (235,))
    franjas = franjas.rotate(24, resample=Image.BICUBIC, center=(W, H))
    capa = franjas.crop((W // 2 + 200, H // 2 + 60, W // 2 + 200 + W, H // 2 + 60 + H))
    im = Image.alpha_composite(im, capa.filter(ImageFilter.GaussianBlur(18)))
    im = Image.alpha_composite(im, capa)
    for n, (x, y, a, ang, blur) in enumerate([(1430, 600, 460, -9, 0), (1820, 230, 220, 16, 3), (980, 930, 240, 12, 2),
                                             (1180, 260, 150, -18, 7)]):
        c = cartucho(a, CUERPOS[(n * 5) % 6], n + 2, *ETIQUETAS[(n * 2 + 1) % 5], hacer_etiqueta=etiqueta_control)
        im = pegar(im, c, x, y, blur, ang)
    acabado(im).save(salida, optimize=True)


if __name__ == "__main__":
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    fondo_controles(out / "Controles.png")
    fondo_mosaico(out / "Controles Mosaico.png")
    fondo_arcoiris(out / "Controles Arcoíris.png")
