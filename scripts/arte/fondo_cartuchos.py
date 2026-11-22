"""Fondo con cartuchos portátiles flotando (arte original, sin marcas).
Uso: python3 fondo_cartuchos.py <salida.png>"""
import math
import random
import sys

from PIL import Image, ImageDraw, ImageFilter

random.seed(11)
W, H = 1920, 1080
MAGENTA, CIAN, AMBAR = (255, 77, 166), (56, 225, 255), (255, 196, 87)


def degradado(w, h, a, b):
    g = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / max(1, h - 1)
        g.putpixel((0, y), tuple(int(x + (z - x) * t) for x, z in zip(a, b)))
    return g.resize((w, h))


def etiqueta(w, h, estilo, c1, c2):
    """Arte inventado para la etiqueta: sin textos ni personajes."""
    im = degradado(w, h, c1, c2).convert("RGBA")
    d = ImageDraw.Draw(im)
    if estilo == 0:  # montañas y sol
        d.ellipse([w * 0.55, h * 0.15, w * 0.85, h * 0.6], fill=AMBAR + (255,))
        d.polygon([(0, h), (w * 0.35, h * 0.35), (w * 0.7, h)], fill=(40, 24, 80, 255))
        d.polygon([(w * 0.4, h), (w * 0.72, h * 0.5), (w, h)], fill=(70, 40, 120, 255))
    elif estilo == 1:  # corazón de pixeles
        px = h / 9
        ox, oy = w / 2 - px * 3.5, h / 2 - px * 3
        for j, fila in enumerate(["0110110", "1111111", "1111111", "0111110", "0011100", "0001000"]):
            for i, ch in enumerate(fila):
                if ch == "1":
                    d.rectangle([ox + i * px, oy + j * px, ox + (i + 1) * px, oy + (j + 1) * px], fill=(255, 255, 255, 240))
    elif estilo == 2:  # estrella
        cx, cy, r = w / 2, h / 2, h * 0.36
        pts = []
        for k in range(10):
            a = -math.pi / 2 + k * math.pi / 5
            rr = r if k % 2 == 0 else r * 0.45
            pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
        d.polygon(pts, fill=AMBAR + (255,))
    elif estilo == 3:  # franjas
        for i in range(6):
            y = h * (0.15 + i * 0.13)
            d.rectangle([0, y, w, y + h * 0.06], fill=(255, 255, 255, 70 + i * 25))
    else:  # planeta con anillo
        d.ellipse([w * 0.3, h * 0.2, w * 0.7, h * 0.8], fill=CIAN + (255,))
        d.arc([w * 0.12, h * 0.38, w * 0.88, h * 0.66], 200, 340, fill=(255, 255, 255, 230), width=max(2, int(h * 0.05)))
    return im


def cartucho(ancho, cuerpo, estilo, c1, c2, hacer_etiqueta=None):
    """Cartucho apaisado con muesca arriba, etiqueta grande y estrías abajo."""
    s = 3
    w, h = int(ancho * s), int(ancho * 0.62 * s)
    im = Image.new("RGBA", (w, h + int(h * 0.08)), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    r = h * 0.1
    oscuro = tuple(max(0, c - 40) for c in cuerpo)
    d.rounded_rectangle([0, h * 0.04, w, h + h * 0.04], radius=r, fill=oscuro + (255,))  # canto
    d.rounded_rectangle([0, 0, w, h], radius=r, fill=cuerpo + (255,))
    # muesca superior a la derecha
    d.rounded_rectangle([w * 0.72, -h * 0.05, w * 0.9, h * 0.08], radius=h * 0.04, fill=(0, 0, 0, 0))
    # brillo del plástico
    d.rounded_rectangle([w * 0.03, h * 0.04, w * 0.6, h * 0.1], radius=h * 0.03, fill=(255, 255, 255, 45))
    # etiqueta
    lx0, ly0, lx1, ly1 = w * 0.1, h * 0.16, w * 0.9, h * 0.78
    marco = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(marco).rounded_rectangle([lx0 - 4 * s, ly0 - 4 * s, lx1 + 4 * s, ly1 + 4 * s], radius=h * 0.05,
                                            fill=(250, 246, 255, 255))
    im = Image.alpha_composite(im, marco)
    et = (hacer_etiqueta or etiqueta)(int(lx1 - lx0), int(ly1 - ly0), estilo, c1, c2)
    m = Image.new("L", et.size, 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, et.width - 1, et.height - 1], radius=h * 0.035, fill=255)
    im.paste(et, (int(lx0), int(ly0)), m)
    d = ImageDraw.Draw(im)
    # estrías de agarre abajo
    for i in range(9):
        x = w * 0.3 + i * w * 0.045
        d.rounded_rectangle([x, h * 0.84, x + w * 0.02, h * 0.95], radius=w * 0.008, fill=oscuro + (255,))
    # flecha de inserción
    d.polygon([(w * 0.06, h * 0.86), (w * 0.12, h * 0.86), (w * 0.09, h * 0.94)], fill=oscuro + (255,))
    return im.resize((im.width // s, im.height // s), Image.LANCZOS)


def main(salida):
    im = degradado(W, H, (22, 14, 46), (10, 8, 22)).convert("RGBA")
    # resplandores de color
    luz = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(luz)
    d.ellipse([W * 0.55, H * 0.35, W * 1.15, H * 1.15], fill=MAGENTA + (70,))
    d.ellipse([-W * 0.2, H * 0.55, W * 0.4, H * 1.3], fill=CIAN + (45,))
    im = Image.alpha_composite(im, luz.filter(ImageFilter.GaussianBlur(160)))
    # estrellas
    est = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(est)
    for _ in range(220):
        x, y, t = random.randrange(W), random.randrange(H), random.choice([2, 2, 3])
        d.rectangle([x, y, x + t, y + t], fill=(240, 230, 255, random.randint(50, 170)))
    im = Image.alpha_composite(im, est)

    cuerpos = [(120, 92, 230), (40, 40, 52), (226, 70, 140), (36, 170, 190), (240, 175, 70), (160, 160, 175)]
    etiquetas = [((255, 120, 180), (110, 60, 200)), ((70, 200, 255), (40, 70, 180)), ((255, 210, 110), (240, 90, 90)),
                 ((120, 240, 190), (30, 120, 140)), ((190, 140, 255), (60, 30, 110))]
    # (x, y, ancho, ángulo, desenfoque): lejos (borrosos) y cerca (nítidos), fuera de la zona de tarjetas
    lugares = [
        (1500, 140, 210, -18, 6), (1180, 300, 160, 12, 8), (260, 880, 170, -10, 7), (900, 560, 140, 25, 9),
        (1760, 520, 190, 8, 5), (620, 760, 150, -28, 8),
        (1380, 620, 340, -12, 0), (1700, 900, 300, 16, 0), (980, 900, 280, -6, 0), (420, 1010, 260, 20, 1),
        (1660, 330, 230, 22, 2),
    ]
    for n, (x, y, a, ang, blur) in enumerate(lugares):
        c = cartucho(a, cuerpos[n % len(cuerpos)], n % 5, *etiquetas[(n * 2) % len(etiquetas)])
        c = c.rotate(ang, resample=Image.BICUBIC, expand=True)
        sombra = Image.new("RGBA", c.size, (0, 0, 0, 0))
        sombra.putalpha(c.split()[3].point(lambda v: v * 0.55))
        capa = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        capa.paste(sombra, (x - c.width // 2 + 10, y - c.height // 2 + 18), sombra)
        capa = capa.filter(ImageFilter.GaussianBlur(14 + blur))
        cc = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        cc.paste(c, (x - c.width // 2, y - c.height // 2), c)
        if blur:
            cc = cc.filter(ImageFilter.GaussianBlur(blur))
            r, g, b, al = cc.split()
            cc = Image.merge("RGBA", (r, g, b, al.point(lambda v: int(v * 0.7))))
        im = Image.alpha_composite(im, capa)
        im = Image.alpha_composite(im, cc)
    # velo arriba a la izquierda, donde van las tarjetas
    velo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(velo).ellipse([-W * 0.4, -H * 0.6, W * 0.75, H * 0.75], fill=(10, 8, 22, 170))
    im = Image.alpha_composite(im, velo.filter(ImageFilter.GaussianBlur(140)))
    sc = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(sc)
    for y in range(0, H, 4):
        d.line([0, y, W, y], fill=(0, 0, 0, 22))
    im = Image.alpha_composite(im, sc)
    im.convert("RGB").save(salida, optimize=True)


if __name__ == "__main__":
    main(sys.argv[1])
