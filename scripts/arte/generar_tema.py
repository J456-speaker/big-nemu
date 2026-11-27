"""Genera el tema "Noche Retro" del emulador (arte original de Claude).

Uso: python3 generar_tema.py <carpeta-salida> <fuente-titulos.ttf> <fuente-menu.ttf>
"""
import math
import random
import shutil
import struct
import sys
import wave
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

SALIDA = Path(sys.argv[1])
FUENTE_TITULO = sys.argv[2]
FUENTE_MENU = sys.argv[3]
SALIDA.mkdir(parents=True, exist_ok=True)
random.seed(7)

# Paleta
NOCHE = (13, 10, 26)
INDIGO = (27, 20, 58)
MORADO = (64, 38, 120)
MAGENTA = (255, 77, 166)
CIAN = (56, 225, 255)
AMBAR = (255, 196, 87)
TEXTO = (244, 241, 255)
PANEL = (24, 19, 44)


def degradado(w, h, arriba, abajo):
    g = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / max(1, h - 1)
        g.putpixel((0, y), tuple(int(a + (b - a) * t) for a, b in zip(arriba, abajo)))
    return g.resize((w, h))


def degradado_horizontal(w, h, izq, der):
    g = Image.new("RGB", (w, 1))
    for x in range(w):
        t = x / max(1, w - 1)
        g.putpixel((x, 0), tuple(int(a + (b - a) * t) for a, b in zip(izq, der)))
    return g.resize((w, h))


def mascara_redondeada(w, h, r, s=4):
    m = Image.new("L", (w * s, h * s), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, w * s - 1, h * s - 1], radius=r * s, fill=255)
    return m.resize((w, h), Image.LANCZOS)


def brillo(capa, radio, intensidad=1.0):
    b = capa.filter(ImageFilter.GaussianBlur(radio))
    if intensidad != 1.0:
        r, g, bb, a = b.split()
        a = a.point(lambda v: min(255, int(v * intensidad)))
        b = Image.merge("RGBA", (r, g, bb, a))
    return b


# ---------------------------------------------------------------- fondo
def fondo():
    W, H = 1920, 1080
    im = degradado(W, H, (20, 13, 42), NOCHE).convert("RGBA")
    # resplandor del horizonte
    hz = int(H * 0.68)
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(glow)
    d.ellipse([W * 0.15, hz - 260, W * 0.85, hz + 160], fill=MAGENTA + (90,))
    d.ellipse([W * 0.30, hz - 120, W * 0.70, hz + 60], fill=(255, 140, 90, 110))
    im = Image.alpha_composite(im, glow.filter(ImageFilter.GaussianBlur(120)))
    # estrellas en pixeles
    est = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(est)
    for _ in range(260):
        x, y = random.randrange(W), random.randrange(int(hz * 0.95))
        t = random.choice([2, 2, 2, 4])
        a = random.randint(60, 200)
        c = random.choice([TEXTO, CIAN, (255, 200, 240)])
        d.rectangle([x, y, x + t - 1, y + t - 1], fill=c + (a,))
    im = Image.alpha_composite(im, est)
    # suelo con cuadrícula en perspectiva
    suelo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(suelo)
    sd.rectangle([0, hz, W, H], fill=(12, 8, 24, 255))
    color = (190, 80, 255)
    for i in range(1, 24):  # horizontales que se juntan en el horizonte
        t = (i / 24) ** 2.2
        y = hz + t * (H - hz)
        a = int(40 + 170 * t)
        sd.line([0, y, W, y], fill=color + (a,), width=2)
    for k in range(-30, 31):  # líneas hacia el punto de fuga
        x_bajo = W / 2 + k * 140
        sd.line([W / 2 + k * 6, hz, x_bajo, H], fill=color + (150,), width=2)
    im = Image.alpha_composite(im, brillo(suelo, 6, 1.2))
    im = Image.alpha_composite(im, suelo)
    # línea del horizonte
    hl = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(hl).line([0, hz, W, hz], fill=MAGENTA + (255,), width=3)
    im = Image.alpha_composite(im, brillo(hl, 10, 2.0))
    im = Image.alpha_composite(im, hl)
    # velo oscuro para que las tarjetas resalten, más fuerte arriba
    velo = degradado(W, H, (8, 6, 18), (8, 6, 18)).convert("RGBA")
    a = degradado(W, H, (150, 150, 150), (60, 60, 60)).convert("L")
    velo.putalpha(a)
    im = Image.alpha_composite(im, velo)
    # sol en franjas
    sol = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    r = 230
    cx, cy = W // 2, hz - 30
    sd = degradado(2 * r, 2 * r, (255, 214, 102), (255, 70, 160)).convert("RGBA")
    m = Image.new("L", (2 * r, 2 * r), 0)
    md = ImageDraw.Draw(m)
    md.ellipse([0, 0, 2 * r - 1, 2 * r - 1], fill=235)
    for i in range(7):  # franjas horizontales en la parte baja del sol
        y = int(r * 1.05 + i * 26)
        md.rectangle([0, y, 2 * r, y + 6 + i * 2], fill=0)
    md.rectangle([0, r + 30 + 7 * 26, 2 * r, 2 * r], fill=0)
    sd.putalpha(m)
    sol.paste(sd, (cx - r, cy - r), sd)
    im = Image.alpha_composite(im, brillo(sol, 40, 0.8))
    im = Image.alpha_composite(im, sol)
    # líneas de barrido muy suaves
    sc = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(sc)
    for y in range(0, H, 4):
        d.line([0, y, W, y], fill=(0, 0, 0, 28))
    im = Image.alpha_composite(im, sc)
    im.convert("RGB").save(SALIDA / "fondo.png", optimize=True)


# ---------------------------------------------------------------- logo
def cartucho(t, cuerpo=MAGENTA, etiqueta=CIAN):
    s = 4
    T = t * s
    im = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = T * 0.12
    x0, y0, x1, y1 = m, m * 0.5, T - m, T - m * 0.5
    c = T * 0.17
    d.rounded_rectangle([x0, y0, x1, y1], radius=T * 0.07, fill=cuerpo + (255,))
    d.polygon([(x1 - c, y0 - 2), (x1 + 2, y0 - 2), (x1 + 2, y0 + c)], fill=(0, 0, 0, 0))
    lx0, ly0, lx1, ly1 = x0 + T * 0.09, y0 + T * 0.13, x1 - T * 0.09, y0 + T * 0.55
    d.rounded_rectangle([lx0, ly0, lx1, ly1], radius=T * 0.04, fill=(250, 246, 255, 255))
    d.rounded_rectangle([lx0 + T * 0.05, ly0 + T * 0.05, lx1 - T * 0.05, ly1 - T * 0.05], radius=T * 0.03,
                        fill=etiqueta + (255,))
    # pequeño "pixel" decorativo en la etiqueta
    px = T * 0.06
    bx, by = (lx0 + lx1) / 2 - px * 1.5, (ly0 + ly1) / 2 - px
    for i, j in [(0, 0), (1, 0), (2, 0), (1, 1)]:
        d.rectangle([bx + i * px, by + j * px, bx + (i + 1) * px - 1, by + (j + 1) * px - 1], fill=(255, 255, 255, 230))
    n = 7
    ancho = (x1 - x0 - T * 0.2) / (n * 2 - 1)
    for i in range(n):
        cx = x0 + T * 0.1 + i * 2 * ancho
        d.rectangle([cx, y1 - T * 0.13, cx + ancho, y1 - T * 0.04], fill=AMBAR + (255,))
    return im.resize((t, t), Image.LANCZOS)


def logo():
    W, H = 600, 150
    s = 2
    im = Image.new("RGBA", (W * s, H * s), (0, 0, 0, 0))
    ic = cartucho(118 * s)
    im.paste(ic, (6 * s, 16 * s), ic)
    tam = 84
    while tam > 20:  # ajusta el título al ancho disponible
        f = ImageFont.truetype(FUENTE_TITULO, tam * s)
        b = f.getbbox("GBUA")
        if b[2] - b[0] <= (W - 150) * s:
            break
        tam -= 2
    fs = ImageFont.truetype(FUENTE_MENU, 20 * s)
    texto = "GBUA"
    tx, ty = 136 * s, 24 * s
    caja = f.getbbox(texto)
    tw, th = caja[2] - caja[0], caja[3] - caja[1]
    mascara = Image.new("L", im.size, 0)
    ImageDraw.Draw(mascara).text((tx, ty), texto, font=f, fill=255)
    relleno = degradado_horizontal(im.width, im.height, MAGENTA, CIAN).convert("RGBA")
    relleno.putalpha(mascara)
    sombra = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(sombra).text((tx + 3 * s, ty + 4 * s), texto, font=f, fill=(0, 0, 0, 160))
    im = Image.alpha_composite(im, sombra.filter(ImageFilter.GaussianBlur(3 * s)))
    im = Image.alpha_composite(im, brillo(relleno, 10 * s, 0.7))
    im = Image.alpha_composite(im, relleno)
    ImageDraw.Draw(im).text((tx + 4 * s, ty + th + 22 * s), "ULTRA ADVANCE EMULATOR", font=fs,
                            fill=(200, 190, 230, 220))
    im.resize((W, H), Image.LANCZOS).save(SALIDA / "logo.png", optimize=True)


# ---------------------------------------------------------------- tarjetas
def tarjeta(seleccionada):
    W, H, R = 360, 400, 30
    m = 10  # margen para el brillo
    lienzo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    iw, ih = W - 2 * m, H - 2 * m
    arriba = (52, 40, 96) if seleccionada else (38, 30, 70)
    abajo = (30, 23, 56) if seleccionada else (24, 19, 44)
    cuerpo = degradado(iw, ih, arriba, abajo).convert("RGBA")
    # franja inferior más oscura para el título
    franja = Image.new("RGBA", (iw, ih), (0, 0, 0, 0))
    ImageDraw.Draw(franja).rectangle([0, int(ih * 0.64), iw, ih], fill=(10, 8, 20, 120))
    cuerpo = Image.alpha_composite(cuerpo, franja)
    # destello en la esquina
    luz = Image.new("RGBA", (iw, ih), (0, 0, 0, 0))
    ImageDraw.Draw(luz).ellipse([-iw * 0.3, -ih * 0.35, iw * 0.7, ih * 0.35], fill=(255, 255, 255, 18))
    cuerpo = Image.alpha_composite(cuerpo, luz.filter(ImageFilter.GaussianBlur(30)))
    cuerpo.putalpha(mascara_redondeada(iw, ih, R))

    borde = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    if seleccionada:
        aro = degradado(W, H, MAGENTA, CIAN).convert("RGBA")
        ext = mascara_redondeada(iw + 8, ih + 8, R + 4)
        anillo = Image.new("L", (W, H), 0)
        anillo.paste(ext, (m - 4, m - 4))
        hueco = Image.new("L", (W, H), 0)
        hueco.paste(mascara_redondeada(iw - 2, ih - 2, R - 1), (m + 1, m + 1))
        anillo = ImageChops.subtract(anillo, hueco)
        aro.putalpha(anillo)
        lienzo = Image.alpha_composite(lienzo, brillo(aro, 8, 1.6))
        borde = aro
    else:
        ext = Image.new("L", (W, H), 0)
        ext.paste(mascara_redondeada(iw, ih, R), (m, m))
        hueco = Image.new("L", (W, H), 0)
        hueco.paste(mascara_redondeada(iw - 4, ih - 4, R - 2), (m + 2, m + 2))
        anillo = ImageChops.subtract(ext, hueco).point(lambda v: v * 0.35)
        borde = Image.new("RGBA", (W, H), (190, 170, 255, 255))
        borde.putalpha(anillo)
    capa = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    capa.paste(cuerpo, (m, m), cuerpo)
    lienzo = Image.alpha_composite(lienzo, capa)
    lienzo = Image.alpha_composite(lienzo, borde)
    nombre = "tarjeta-seleccionada.png" if seleccionada else "tarjeta.png"
    lienzo.save(SALIDA / nombre, optimize=True)


# ---------------------------------------------------------------- consolas
def portatil(horizontal, cuerpo, pantalla, botones, acento):
    s = 4
    T = 256 * s
    im = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    if horizontal:
        x0, y0, x1, y1 = T * 0.06, T * 0.24, T * 0.94, T * 0.78
        rad = T * 0.17
    else:
        x0, y0, x1, y1 = T * 0.22, T * 0.06, T * 0.78, T * 0.94
        rad = T * 0.07
    # sombra
    sombra = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    ImageDraw.Draw(sombra).rounded_rectangle([x0 + T * 0.02, y0 + T * 0.03, x1 + T * 0.02, y1 + T * 0.03], radius=rad,
                                             fill=(0, 0, 0, 120))
    im = Image.alpha_composite(im, sombra.filter(ImageFilter.GaussianBlur(T * 0.02)))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([x0, y0, x1, y1], radius=rad, fill=cuerpo + (255,))
    # brillo superior del plástico
    luz = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    ImageDraw.Draw(luz).rounded_rectangle([x0 + T * 0.02, y0 + T * 0.015, x1 - T * 0.02, y0 + (y1 - y0) * 0.35],
                                          radius=rad * 0.8, fill=(255, 255, 255, 40))
    im = Image.alpha_composite(im, luz.filter(ImageFilter.GaussianBlur(T * 0.01)))
    d = ImageDraw.Draw(im)
    if horizontal:
        bx0, by0, bx1, by1 = T * 0.30, y0 + T * 0.06, T * 0.70, y1 - T * 0.08
        sx0, sy0, sx1, sy1 = bx0 + T * 0.035, by0 + T * 0.035, bx1 - T * 0.035, by1 - T * 0.035
        cruz = (T * 0.17, (y0 + y1) / 2 - T * 0.01)
        bot = [(T * 0.80, (y0 + y1) / 2 - T * 0.05), (T * 0.86, (y0 + y1) / 2 + T * 0.02)]
        hombros = True
    else:
        bx0, by0, bx1, by1 = x0 + T * 0.05, y0 + T * 0.05, x1 - T * 0.05, y0 + T * 0.43
        sx0, sy0, sx1, sy1 = bx0 + T * 0.06, by0 + T * 0.045, bx1 - T * 0.06, by1 - T * 0.05
        cruz = (x0 + T * 0.12, y0 + T * 0.60)
        bot = [(x1 - T * 0.15, y0 + T * 0.62), (x1 - T * 0.08, y0 + T * 0.56)]
        hombros = False
    d.rounded_rectangle([bx0, by0, bx1, by1], radius=T * 0.03, fill=(30, 28, 44, 255))
    pant = degradado(int(sx1 - sx0), int(sy1 - sy0), pantalla[0], pantalla[1]).convert("RGBA")
    pm = mascara_redondeada(pant.width, pant.height, int(T * 0.012), 1)
    pant.putalpha(pm)
    im.paste(pant, (int(sx0), int(sy0)), pant)
    d = ImageDraw.Draw(im)
    # pequeño corazón de pixeles en la pantalla (detalle propio)
    px = (sx1 - sx0) / 16
    ox, oy = (sx0 + sx1) / 2 - px * 3.5, (sy0 + sy1) / 2 - px * 3
    corazon = ["0110110", "1111111", "1111111", "0111110", "0011100", "0001000"]
    for j, fila in enumerate(corazon):
        for i, ch in enumerate(fila):
            if ch == "1":
                d.rectangle([ox + i * px, oy + j * px, ox + (i + 1) * px - 1, oy + (j + 1) * px - 1],
                            fill=acento + (235,))
    # cruceta
    cx, cy = cruz
    a, l = T * 0.032, T * 0.085
    d.rounded_rectangle([cx - l, cy - a, cx + l, cy + a], radius=T * 0.01, fill=(36, 34, 52, 255))
    d.rounded_rectangle([cx - a, cy - l, cx + a, cy + l], radius=T * 0.01, fill=(36, 34, 52, 255))
    # botones
    for bx, by in bot:
        r = T * 0.042
        d.ellipse([bx - r, by - r, bx + r, by + r], fill=botones + (255,))
        d.ellipse([bx - r * 0.55, by - r * 0.7, bx + r * 0.1, by - r * 0.15], fill=(255, 255, 255, 70))
    # start/select
    if horizontal:
        for i in range(2):
            yy = y1 - T * 0.05 - i * T * 0.045
            d.rounded_rectangle([T * 0.14, yy - T * 0.01, T * 0.2, yy + T * 0.01], radius=T * 0.01,
                                fill=(36, 34, 52, 200))
    else:
        for i in range(2):
            xx = (x0 + x1) / 2 - T * 0.07 + i * T * 0.09
            d.rounded_rectangle([xx, y1 - T * 0.12, xx + T * 0.06, y1 - T * 0.1], radius=T * 0.01,
                                fill=(36, 34, 52, 200))
    if hombros:
        d.rounded_rectangle([x0 + T * 0.08, y0 - T * 0.02, x0 + T * 0.26, y0 + T * 0.03], radius=T * 0.02,
                            fill=tuple(max(0, c - 30) for c in cuerpo) + (255,))
        d.rounded_rectangle([x1 - T * 0.26, y0 - T * 0.02, x1 - T * 0.08, y0 + T * 0.03], radius=T * 0.02,
                            fill=tuple(max(0, c - 30) for c in cuerpo) + (255,))
    return im.resize((256, 256), Image.LANCZOS)


def consolas():
    # Clásica: ámbar con pantalla de dos tonos
    portatil(False, (245, 176, 66), ((88, 70, 140), (52, 40, 96)), (40, 30, 80), AMBAR).save(
        SALIDA / "consola-gb.png", optimize=True)
    # Color: verde azulado con pantalla brillante
    portatil(False, (38, 196, 214), ((255, 236, 200), (255, 180, 200)), (255, 77, 166), MAGENTA).save(
        SALIDA / "consola-gbc.png", optimize=True)
    # Advance: horizontal, morado índigo con pantalla cian
    portatil(True, (150, 96, 255), ((110, 236, 255), (60, 120, 255)), (255, 214, 102), MAGENTA).save(
        SALIDA / "consola-gba.png", optimize=True)


# ---------------------------------------------------------------- pausa
def pausa():
    W, H, R, m = 800, 900, 44, 16
    iw, ih = W - 2 * m, H - 2 * m
    lienzo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    cuerpo = degradado(iw, ih, (34, 26, 66), (18, 14, 34)).convert("RGBA")
    # banda superior con franjas como el sol del fondo
    banda = Image.new("RGBA", (iw, ih), (0, 0, 0, 0))
    bd = ImageDraw.Draw(banda)
    for i in range(6):
        y = 14 + i * 12
        bd.rectangle([0, y, iw, y + 3 + i], fill=MAGENTA + (40 + i * 18,))
    cuerpo = Image.alpha_composite(cuerpo, banda)
    sc = Image.new("RGBA", (iw, ih), (0, 0, 0, 0))
    d = ImageDraw.Draw(sc)
    for y in range(0, ih, 4):
        d.line([0, y, iw, y], fill=(0, 0, 0, 30))
    cuerpo = Image.alpha_composite(cuerpo, sc)
    cuerpo.putalpha(mascara_redondeada(iw, ih, R))
    aro = degradado(W, H, MAGENTA, CIAN).convert("RGBA")
    ext = Image.new("L", (W, H), 0)
    ext.paste(mascara_redondeada(iw + 6, ih + 6, R + 3), (m - 3, m - 3))
    hueco = Image.new("L", (W, H), 0)
    hueco.paste(mascara_redondeada(iw, ih, R), (m, m))
    aro.putalpha(ImageChops.subtract(ext, hueco))
    lienzo = Image.alpha_composite(lienzo, brillo(aro, 10, 1.5))
    capa = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    capa.paste(cuerpo, (m, m), cuerpo)
    lienzo = Image.alpha_composite(lienzo, capa)
    lienzo = Image.alpha_composite(lienzo, aro)
    lienzo.save(SALIDA / "pausa.png", optimize=True)


# ---------------------------------------------------------------- ícono
def icono():
    T = 256
    base = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    fondo = degradado(T - 16, T - 16, (60, 36, 120), (20, 14, 40)).convert("RGBA")
    fondo.putalpha(mascara_redondeada(T - 16, T - 16, 52))
    base.paste(fondo, (8, 8), fondo)
    c = cartucho(196)
    capa = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    capa.paste(c, (30, 32), c)
    base = Image.alpha_composite(base, brillo(capa, 10, 0.9))
    base = Image.alpha_composite(base, capa)
    base.save(SALIDA / "icono.png", optimize=True)
    return base


# ---------------------------------------------------------------- sonidos
def onda(notas, nombre, volumen=0.22, frecuencia=44100):
    muestras = []
    for f, dur in notas:
        n = int(frecuencia * dur)
        for i in range(n):
            t = i / frecuencia
            env = min(1.0, i / 120) * (1 - i / n) ** 1.6
            v = 1.0 if (t * f) % 1.0 < 0.5 else -1.0  # onda cuadrada, sonido de consola portátil
            muestras.append(int(32767 * volumen * env * v))
    with wave.open(str(SALIDA / nombre), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(frecuencia)
        w.writeframes(b"".join(struct.pack("<h", s) for s in muestras))


def sonidos():
    onda([(1320, 0.035)], "mover.wav", 0.16)
    onda([(660, 0.06), (880, 0.06), (1320, 0.14)], "elegir.wav", 0.2)


def tema_json():
    (SALIDA / "tema.json").write_text(
        '{\n'
        '  "texto": "#F4F1FF",\n'
        '  "texto-secundario": "#A9A0CC",\n'
        '  "acento": "#FF4DA6",\n'
        '  "boton": "#2A2150",\n'
        '  "boton-encima": "#3C2F70",\n'
        '  "panel": "#1A1433F0",\n'
        '  "pixelado": false,\n'
        '  "tamaño-fuente": 18\n'
        '}\n', encoding="utf-8")


fondo()
# logo(): el logo ahora es el dibujo de Esteban (scripts/icono.py)
tarjeta(False)
tarjeta(True)
# consolas(): ahora son solo la sigla (scripts/arte/portadas_sigla.py)
pausa()
# icono(): ahora sale del logo de Esteban (scripts/icono.py)
sonidos()
tema_json()
shutil.copy(FUENTE_MENU, SALIDA / "fuente.ttf")
print("listo:", sorted(p.name for p in SALIDA.iterdir()))
