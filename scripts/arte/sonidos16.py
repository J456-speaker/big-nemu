"""Efectos de sonido originales con estilo de consola de 16 bits.
Pulsos con ancho variable, campanas FM, eco y un filtro suave, a 32 kHz.
Uso: python3 sonidos16.py <carpeta-Tema>"""
import math
import struct
import sys
import wave
from pathlib import Path

FS = 32000


def nota(n):  # número MIDI a Hz
    return 440.0 * 2 ** ((n - 69) / 12)


def pulso(f, t, ancho=0.5):
    return 1.0 if (f * t) % 1.0 < ancho else -1.0


def triangulo(f, t):
    x = (f * t) % 1.0
    return 4 * x - 1 if x < 0.5 else 3 - 4 * x


def campana(f, t, indice=2.5, caida=6.0):  # FM sencilla
    mod = indice * math.exp(-caida * t) * math.sin(2 * math.pi * f * 3.5 * t)
    return math.sin(2 * math.pi * f * t + mod)


def envolvente(i, n, ataque=0.004, curva=1.8):
    a = int(FS * ataque)
    sube = min(1.0, i / a) if a else 1.0
    return sube * (1 - i / n) ** curva


def render(eventos, dur):
    """eventos: (inicio_s, dur_s, función(t_local) -> muestra, volumen)"""
    n = int(FS * dur)
    buf = [0.0] * n
    for ini, d, fn, vol in eventos:
        i0, m = int(ini * FS), int(d * FS)
        for i in range(m):
            if i0 + i < n:
                buf[i0 + i] += vol * envolvente(i, m) * fn(i / FS)
    return buf


def eco_y_filtro(buf, retraso=0.085, fb=0.32):
    n = len(buf)
    d = int(retraso * FS)
    izq, der = buf[:], buf[:]
    for i in range(d, n):  # eco cruzado, como la reverberación de las consolas de 16 bits
        izq[i] += fb * der[i - d]
        der[i] += fb * izq[i - d] * 0.9
    salida = []
    pi = pd = 0.0
    for a, b in zip(izq, der):  # paso bajo de un polo: suaviza el borde digital
        pi += 0.55 * (a - pi)
        pd += 0.55 * (b - pd)
        salida.append((pi, pd))
    pico = max(1e-6, max(max(abs(x), abs(y)) for x, y in salida))
    escala = 0.8 / pico
    return [(x * escala, y * escala) for x, y in salida]


def guardar(ruta, muestras, volumen):
    with wave.open(str(ruta), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(FS)
        w.writeframes(b"".join(struct.pack("<hh", int(32767 * volumen * x), int(32767 * volumen * y))
                               for x, y in muestras))


def con_cola(dur):
    return dur + 0.25  # espacio para el eco


def main(carpeta):
    carpeta = Path(carpeta)
    # mover: un clic corto y suave
    f1, f2 = nota(91), nota(79)
    s = render([(0, 0.045, lambda t: 0.6 * pulso(f1, t, 0.25) + 0.4 * triangulo(f2, t), 0.5)], con_cola(0.05))
    guardar(carpeta / "mover.wav", eco_y_filtro(s, 0.06, 0.2), 0.32)

    # elegir: arpegio ascendente brillante con campana
    ev = []
    for k, n in enumerate([72, 76, 79, 84]):
        f = nota(n)
        ev.append((k * 0.055, 0.16 if k < 3 else 0.32,
                   (lambda f: lambda t: 0.5 * pulso(f, t, 0.25) + 0.5 * campana(f, t))(f), 0.45))
    ev.append((0, 0.4, (lambda f: lambda t: triangulo(f, t))(nota(48)), 0.35))  # bajo
    guardar(carpeta / "elegir.wav", eco_y_filtro(render(ev, con_cola(0.5))), 0.55)

    # pausa: dos campanas descendentes
    ev = [(0, 0.22, (lambda f: lambda t: campana(f, t, 3.0))(nota(79)), 0.6),
          (0.11, 0.35, (lambda f: lambda t: campana(f, t, 3.0))(nota(74)), 0.6)]
    guardar(carpeta / "pausa.wav", eco_y_filtro(render(ev, con_cola(0.5))), 0.5)

    # volver: barrido descendente
    def barrido(t):
        f = 1300 * math.exp(-9 * t) + 380
        return pulso(f, t, 0.5 - 0.3 * min(1, t * 8))
    guardar(carpeta / "volver.wav", eco_y_filtro(render([(0, 0.13, barrido, 0.5)], con_cola(0.15)), 0.07, 0.25),
            0.38)

    # agregado: tríada ascendente rápida con destellos
    ev = []
    for k, n in enumerate([76, 81, 88]):
        ev.append((k * 0.04, 0.12 if k < 2 else 0.4, (lambda f: lambda t: campana(f, t, 2.0, 4.0))(nota(n)), 0.5))
    for k in range(6):  # destellos agudos
        ev.append((0.12 + k * 0.035, 0.05, (lambda f: lambda t: pulso(f, t, 0.125))(nota(96 + (k % 3) * 2)), 0.18))
    guardar(carpeta / "agregado.wav", eco_y_filtro(render(ev, con_cola(0.55))), 0.5)

    # error: dos notas graves y ásperas
    ev = [(0, 0.09, lambda t: 0.5 * pulso(nota(45), t, 0.5) + 0.5 * pulso(nota(45) * 1.01, t, 0.25), 0.5),
          (0.12, 0.16, lambda t: 0.5 * pulso(nota(44), t, 0.5) + 0.5 * pulso(nota(44) * 1.01, t, 0.25), 0.5)]
    guardar(carpeta / "error.wav", eco_y_filtro(render(ev, con_cola(0.3)), 0.07, 0.2), 0.42)


if __name__ == "__main__":
    main(sys.argv[1])
