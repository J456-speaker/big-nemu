"""Paquetes de efectos de sonido originales para Big Nemu (además del Clásico).
Cada paquete es una carpeta en Tema/Sonidos con mover, elegir, pausa, volver, agregado y error.
Uso: python3 sonidos_paquetes.py <carpeta-Tema>"""
import math
import random
import struct
import sys
import wave
from pathlib import Path

FS = 32000
NOMBRES = ["mover", "elegir", "pausa", "volver", "agregado", "error"]


def nota(n):
    return 440.0 * 2 ** ((n - 69) / 12)


def env(i, m, ataque=0.003, curva=2.0):
    a = max(1, int(FS * ataque))
    return min(1.0, i / a) * (1 - i / m) ** curva


def render(eventos, dur):
    """eventos: (inicio, duración, fn(t) -> muestra, volumen, curva)"""
    n = int(FS * dur)
    buf = [0.0] * n
    for ini, d, fn, vol, curva in eventos:
        i0, m = int(ini * FS), int(d * FS)
        for i in range(m):
            if i0 + i < n:
                buf[i0 + i] += vol * env(i, m, curva=curva) * fn(i / FS)
    return buf


def guardar(ruta, buf, volumen=0.75, eco=0.0):
    if eco:
        d = int(0.07 * FS)
        for i in range(d, len(buf)):
            buf[i] += eco * buf[i - d]
    pico = max(1e-6, max(abs(x) for x in buf))
    with wave.open(str(ruta), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(FS)
        w.writeframes(b"".join(struct.pack("<h", int(32767 * volumen * x / pico)) for x in buf))


# --- formas de onda ---
def cuadrada(f, ancho=0.5):
    return lambda t: 1.0 if (f * t) % 1.0 < ancho else -1.0


def seno(f):
    return lambda t: math.sin(2 * math.pi * f * t)


def marimba(f):  # seno con un parcial agudo que se apaga rápido
    return lambda t: math.sin(2 * math.pi * f * t) + 0.35 * math.exp(-40 * t) * math.sin(2 * math.pi * f * 4 * t)


def campana(f, indice=3.0):  # FM de campanita
    return lambda t: math.sin(2 * math.pi * f * t + indice * math.exp(-5 * t) * math.sin(2 * math.pi * f * 2.76 * t))


def burbuja(f0, f1, dur):  # tono que sube rápido, como una burbuja que revienta
    def fn(t):
        x = min(1.0, t / dur)
        f = f0 + (f1 - f0) * (x ** 0.6)
        return math.sin(2 * math.pi * f * t)
    return fn


def ruido(semilla=7):
    r = random.Random(semilla)
    return lambda t: r.uniform(-1, 1)


# --- paquetes ---
def retro():  # 8 bits: cuadradas secas, sin eco
    E = lambda n, ini, d, v=0.5, a=0.5, c=1.2: (ini, d, cuadrada(nota(n), a), v, c)
    return {
        "mover": (render([E(84, 0, 0.035, 0.4, 0.25)], 0.04), 0),
        "elegir": (render([E(76, 0, 0.05), E(88, 0.05, 0.09)], 0.15), 0),
        "pausa": (render([E(81, 0, 0.06, a=0.25), E(76, 0.07, 0.06, a=0.25), E(81, 0.14, 0.06, a=0.25),
                          E(88, 0.21, 0.16, a=0.25)], 0.38), 0),
        "volver": (render([E(79, 0, 0.05), E(72, 0.05, 0.09)], 0.15), 0),
        "agregado": (render([E(72, 0, 0.06), E(76, 0.06, 0.06), E(79, 0.12, 0.06), E(84, 0.18, 0.2)], 0.4), 0),
        "error": (render([E(43, 0, 0.12, 0.6, 0.5, 0.6), E(42, 0.13, 0.18, 0.6, 0.5, 0.8)], 0.32), 0),
    }


def suave():  # marimba de madera, con un poco de eco
    E = lambda n, ini, d, v=0.6: (ini, d, marimba(nota(n)), v, 2.5)
    return {
        "mover": (render([E(79, 0, 0.07, 0.4)], 0.08), 0.15),
        "elegir": (render([E(72, 0, 0.12), E(79, 0.06, 0.2)], 0.3), 0.2),
        "pausa": (render([E(67, 0, 0.3), E(74, 0, 0.3, 0.4), E(79, 0.1, 0.35)], 0.5), 0.25),
        "volver": (render([E(79, 0, 0.12), E(72, 0.06, 0.2)], 0.3), 0.2),
        "agregado": (render([E(67, 0, 0.15), E(72, 0.08, 0.15), E(76, 0.16, 0.15), E(79, 0.24, 0.4)], 0.7), 0.25),
        "error": (render([E(50, 0, 0.18, 0.7), E(49, 0.12, 0.3, 0.7)], 0.45), 0.1),
    }


def burbujas():  # burbujitas que suben y bajan
    B = lambda f0, f1, ini, d, v=0.6: (ini, d, burbuja(f0, f1, d), v, 1.5)
    return {
        "mover": (render([B(500, 900, 0, 0.045, 0.45)], 0.05), 0),
        "elegir": (render([B(400, 900, 0, 0.07), B(600, 1300, 0.06, 0.08)], 0.16), 0.15),
        "pausa": (render([B(350, 700, 0, 0.08), B(450, 900, 0.09, 0.08), B(600, 1200, 0.18, 0.12)], 0.35), 0.15),
        "volver": (render([B(900, 500, 0, 0.07), B(700, 350, 0.06, 0.09)], 0.17), 0.15),
        "agregado": (render([B(400, 800, 0, 0.07), B(500, 1000, 0.07, 0.07), B(650, 1300, 0.14, 0.07),
                             B(800, 1700, 0.21, 0.12)], 0.4), 0.2),
        "error": (render([B(300, 150, 0, 0.15, 0.7), B(250, 120, 0.13, 0.2, 0.7)], 0.36), 0),
    }


def campanitas():  # campanitas brillantes con eco largo
    E = lambda n, ini, d, v=0.55: (ini, d, campana(nota(n)), v, 1.6)
    return {
        "mover": (render([E(91, 0, 0.08, 0.35)], 0.09), 0.2),
        "elegir": (render([E(84, 0, 0.15), E(91, 0.07, 0.3)], 0.4), 0.3),
        "pausa": (render([E(79, 0, 0.4), E(86, 0.12, 0.45)], 0.6), 0.35),
        "volver": (render([E(91, 0, 0.15), E(84, 0.07, 0.3)], 0.4), 0.3),
        "agregado": (render([E(84, 0, 0.2), E(88, 0.09, 0.2), E(91, 0.18, 0.2), E(96, 0.27, 0.5)], 0.8), 0.35),
        "error": (render([(0, 0.25, campana(nota(55), 6.0), 0.6, 1.2), (0.15, 0.3, campana(nota(54), 6.0), 0.6, 1.4)],
                         0.5), 0.1),
    }


def main(carpeta):
    for nombre, paquete in [("Retro", retro), ("Suave", suave), ("Burbujas", burbujas), ("Campanitas", campanitas)]:
        dest = Path(carpeta) / "Sonidos" / nombre
        dest.mkdir(parents=True, exist_ok=True)
        for clave, (buf, eco) in paquete().items():
            guardar(dest / (clave + ".wav"), buf, eco=eco)
        print("listo", dest)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "dist/Tema")
