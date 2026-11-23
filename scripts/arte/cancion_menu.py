"""Compone y sintetiza la canción original del menú ("Ultra Advance - Tema del menú").
Estilo chiptune de 16 bits: bajo triangular, acordes en arpegio, melodía con vibrato,
batería de ruido y eco. Genera un WAV estéreo a 32 kHz.
Uso: python3 cancion_menu.py <salida.wav>"""
import math
import random
import struct
import sys
import wave

FS = 32000
BPM = 104
NEGRA = 60 / BPM
COMPAS = 4 * NEGRA
random.seed(5)


def hz(n):
    return 440.0 * 2 ** ((n - 69) / 12)


# Progresión en Do mayor (cálida, de menú): I - vi - IV - V y una variación
A = [("C", [48, 60, 64, 67]), ("Am", [45, 57, 60, 64]), ("F", [41, 57, 60, 65]), ("G", [43, 55, 59, 62])]
B = [("F", [41, 57, 60, 65]), ("G", [43, 55, 59, 62]), ("Em", [40, 55, 59, 64]), ("Am", [45, 57, 60, 64]),
     ("Dm", [38, 57, 62, 65]), ("G", [43, 55, 59, 62]), ("C", [48, 55, 60, 64]), ("G7", [43, 53, 59, 62])]
FORMA = A + A + B + A + A  # 24 compases

# Melodía original: (compás, tiempo en negras, duración en negras, nota MIDI)
MELODIA = []
frases = {
    0: [(0, 1, 76), (1, 0.5, 74), (1.5, 0.5, 72), (2, 1.5, 74), (3.5, 0.5, 76)],
    1: [(0, 1.5, 72), (1.5, 0.5, 69), (2, 2, 72)],
    2: [(0, 1, 77), (1, 1, 76), (2, 1, 74), (3, 1, 72)],
    3: [(0, 2.5, 74), (2.5, 0.5, 71), (3, 1, 74)],
    4: [(0, 1, 76), (1, 0.5, 79), (1.5, 0.5, 76), (2, 1, 74), (3, 1, 72)],
    5: [(0, 1, 72), (1, 1, 76), (2, 2, 81)],
    6: [(0, 0.5, 81), (0.5, 0.5, 79), (1, 1, 77), (2, 1, 76), (3, 1, 74)],
    7: [(0, 3, 79), (3, 1, 0)],
    8: [(0, 1, 77), (1, 1, 81), (2, 2, 84)],
    9: [(0, 1, 83), (1, 1, 81), (2, 2, 79)],
    10: [(0, 1, 79), (1, 1, 76), (2, 1, 71), (3, 1, 76)],
    11: [(0, 3, 76), (3, 1, 72)],
    12: [(0, 1, 74), (1, 1, 77), (2, 2, 81)],
    13: [(0, 1, 79), (1, 0.5, 77), (1.5, 0.5, 76), (2, 2, 74)],
    14: [(0, 1, 76), (1, 1, 79), (2, 1, 84), (3, 1, 79)],
    15: [(0, 2, 77), (2, 1, 74), (3, 1, 71)],
}
for c in range(len(FORMA)):
    patron = frases[c % 8] if c < 8 else frases[8 + (c - 8) % 8] if c < 16 else frases[(c - 16) % 8]
    for t, d, n in patron:
        if n:
            MELODIA.append((c, t, d, n))


def pulso(f, t, ancho):
    return 1.0 if (f * t) % 1.0 < ancho else -1.0


def triangulo(f, t):
    x = (f * t) % 1.0
    return 4 * x - 1 if x < 0.5 else 3 - 4 * x


def main(salida):
    dur = len(FORMA) * COMPAS
    n = int(dur * FS)
    mezcla = [0.0] * n

    def agregar(ini, largo, fn, vol, ataque=0.005, liberar=0.06):
        i0, m = int(ini * FS), int(largo * FS)
        a, r = max(1, int(ataque * FS)), max(1, int(liberar * FS))
        for i in range(m):
            if i0 + i >= n:
                break
            env = min(1.0, i / a) * min(1.0, (m - i) / r)
            mezcla[i0 + i] += vol * env * fn(i / FS)

    for c, (_, acorde) in enumerate(FORMA):
        base = c * COMPAS
        bajo = hz(acorde[0] - 12 if acorde[0] > 45 else acorde[0])
        for k in range(8):  # bajo en corcheas, saltando de octava
            f = bajo * (2 if k % 2 else 1)
            agregar(base + k * NEGRA / 2, NEGRA / 2 * 0.9, (lambda f: lambda t: triangulo(f, t))(f), 0.30)
        for k in range(16):  # arpegio en semicorcheas
            nota = acorde[1 + (k % 3)] + (12 if k % 6 >= 3 else 0)
            f = hz(nota)
            agregar(base + k * NEGRA / 4, NEGRA / 4 * 0.8, (lambda f: lambda t: pulso(f, t, 0.125))(f), 0.07)
        for k in range(4):  # batería: bombo en 1 y 3, caja en 2 y 4, platillo en corcheas
            ini = base + k * NEGRA
            if k % 2 == 0:
                agregar(ini, 0.12, lambda t: math.sin(2 * math.pi * (120 * math.exp(-25 * t) + 45) * t), 0.45, 0.001, 0.08)
            else:
                agregar(ini, 0.10, lambda t: random.uniform(-1, 1), 0.16, 0.001, 0.08)
            for h in range(2):
                agregar(ini + h * NEGRA / 2, 0.03, lambda t: random.uniform(-1, 1), 0.05, 0.001, 0.02)

    for c, t, d, nota in MELODIA:  # melodía con vibrato suave
        f = hz(nota)
        largo = d * NEGRA * 0.92
        agregar(c * COMPAS + t * NEGRA, largo,
                (lambda f: lambda t: 0.6 * pulso(f * (1 + 0.006 * math.sin(2 * math.pi * 5.5 * t) * min(1, t * 4)), t, 0.25)
                 + 0.4 * triangulo(f * 2, t))(f), 0.20, 0.01, 0.08)

    # eco estéreo y paso bajo suave
    d1 = int(0.18 * FS)
    izq, der = mezcla[:], mezcla[:]
    for i in range(d1, n):
        izq[i] += 0.28 * der[i - d1]
        der[i] += 0.28 * izq[i - d1] * 0.9
    pi = pd = 0.0
    salida_muestras = []
    for a, b in zip(izq, der):
        pi += 0.5 * (a - pi)
        pd += 0.5 * (b - pd)
        salida_muestras.append((pi, pd))
    # limitador suave: sube el volumen general sin que los golpes de batería recorten
    pico = max(max(abs(x), abs(y)) for x, y in salida_muestras)
    salida_muestras = [(math.tanh(1.9 * x / pico), math.tanh(1.9 * y / pico)) for x, y in salida_muestras]
    k = 0.89
    with wave.open(salida, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(FS)
        w.writeframes(b"".join(struct.pack("<hh", int(32767 * x * k), int(32767 * y * k)) for x, y in salida_muestras))


if __name__ == "__main__":
    main(sys.argv[1])
