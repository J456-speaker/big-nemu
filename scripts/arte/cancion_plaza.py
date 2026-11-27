"""Compone y sintetiza "Big Nemu - Plaza", canción original y tranquila para el menú.
Estilo lounge con aire de bossa nova: piano eléctrico en acordes de séptima, vibráfono
con trémolo en la melodía, contrabajo y percusión suave (aro y shaker).
Melodía y armonía escritas desde cero para Big Nemu. Genera un WAV estéreo a 44.1 kHz.
Uso: python3 cancion_plaza.py <salida.wav>"""
import sys
import wave

import numpy as np

FS = 44100
BPM = 112
NEGRA = 60 / BPM
COMPAS = 4 * NEGRA
rng = np.random.default_rng(11)


def hz(n):
    return 440.0 * 2 ** ((n - 69) / 12)


# Armonía en Sol mayor con acordes de séptima (notas MIDI: bajo, luego voces)
I = ("Gmaj7", 43, [59, 62, 66, 69])
ii = ("Am7", 45, [60, 64, 67, 71])
iii = ("Bm7", 47, [62, 66, 69, 74])
IV = ("Cmaj7", 48, [59, 64, 67, 71])
V7 = ("D7", 50, [60, 66, 69, 72])
VI7 = ("E7", 40, [59, 62, 64, 68])
iv = ("Cm6", 48, [57, 60, 63, 67])
SEC = ("A7", 45, [61, 64, 67, 69])

A = [I, VI7, ii, V7, I, VI7, SEC, V7]
B = [IV, iv, iii, VI7, ii, V7, I, V7]
FORMA = A + A + B + A  # 32 compases

# Melodía original: (tiempo en negras dentro del compás, duración en negras, nota MIDI; 0 = silencio)
FRASES_A = [
    [(0, 1.5, 74), (1.5, 0.5, 71), (2, 1, 74), (3, 0.5, 76), (3.5, 0.5, 74)],
    [(0, 2, 71), (2.5, 0.5, 68), (3, 1, 71)],
    [(0, 1, 72), (1, 0.5, 76), (1.5, 1.5, 79), (3, 1, 76)],
    [(0, 2.5, 78), (3, 0.5, 74), (3.5, 0.5, 72)],
    [(0, 1.5, 71), (1.5, 0.5, 74), (2, 1, 79), (3, 1, 78)],
    [(0, 1, 76), (1, 1, 74), (2, 2, 71)],
    [(0, 0.5, 73), (0.5, 0.5, 76), (1, 1, 79), (2, 1, 81), (3, 1, 79)],
    [(0, 3, 78), (3, 1, 0)],
]
FRASES_A2_FINAL = [(0, 1, 79), (1, 1, 78), (2, 2, 79)]
FRASES_B = [
    [(0, 1, 76), (1, 1, 79), (2, 1.5, 83), (3.5, 0.5, 81)],
    [(0, 2, 79), (2, 1, 75), (3, 1, 72)],
    [(0, 1, 74), (1, 0.5, 78), (1.5, 1.5, 81), (3, 1, 78)],
    [(0, 2.5, 76), (2.5, 0.5, 74), (3, 1, 71)],
    [(0, 1, 72), (1, 1, 76), (2, 1, 79), (3, 1, 83)],
    [(0, 1.5, 81), (1.5, 0.5, 78), (2, 2, 74)],
    [(0, 1, 78), (1, 1, 79), (2, 1.5, 83), (3.5, 0.5, 81)],
    [(0, 2, 81), (2, 1, 78), (3, 1, 74)],
]


def melodia():
    notas = []
    for c in range(len(FORMA)):
        if 16 <= c < 24:
            frase = FRASES_B[c - 16]
        else:
            frase = FRASES_A[c % 8]
            if c in (15, 31):
                frase = FRASES_A2_FINAL
        for t, d, n in frase:
            if n:
                notas.append((c * COMPAS + t * NEGRA, d * NEGRA, n))
    return notas


def env_adsr(m, ataque, caida, sostener, soltar):
    t = np.arange(m) / FS
    e = np.minimum(1.0, t / max(ataque, 1e-4))
    e = np.where(t > ataque, sostener + (1 - sostener) * np.exp(-(t - ataque) / max(caida, 1e-4)), e)
    r = max(1, int(soltar * FS))
    if m > r:
        e[-r:] *= np.linspace(1, 0, r)
    return e


def main(salida):
    dur = len(FORMA) * COMPAS + 2.0
    n = int(dur * FS)
    izq = np.zeros(n)
    der = np.zeros(n)

    def poner(ini, senal, vol, pan=0.0):
        i0 = int(ini * FS)
        m = min(len(senal), n - i0)
        if m <= 0:
            return
        izq[i0:i0 + m] += senal[:m] * vol * (1 - pan) * 0.5 * 2 ** 0.5
        der[i0:i0 + m] += senal[:m] * vol * (1 + pan) * 0.5 * 2 ** 0.5

    def piano(f, largo):  # piano eléctrico por FM: brillo que se apaga rápido
        m = int(largo * FS)
        t = np.arange(m) / FS
        indice = 1.8 * np.exp(-t * 6)
        s = np.sin(2 * np.pi * f * t + indice * np.sin(2 * np.pi * f * t))
        return s * env_adsr(m, 0.004, 0.6, 0.35, 0.12)

    def vibrafono(f, largo):
        m = int((largo + 0.5) * FS)
        t = np.arange(m) / FS
        s = np.sin(2 * np.pi * f * t) + 0.25 * np.sin(2 * np.pi * f * 4 * t) * np.exp(-t * 9)
        tremolo = 1 - 0.25 * (0.5 + 0.5 * np.sin(2 * np.pi * 5.2 * t))
        return s * tremolo * env_adsr(m, 0.003, 0.9, 0.45, 0.35)

    def contrabajo(f, largo):
        m = int(largo * FS)
        t = np.arange(m) / FS
        s = np.sin(2 * np.pi * f * t) + 0.3 * np.sin(2 * np.pi * 2 * f * t) * np.exp(-t * 8)
        return s * env_adsr(m, 0.006, 0.35, 0.4, 0.06)

    def aro(largo=0.05):
        m = int(largo * FS)
        t = np.arange(m) / FS
        return (np.sin(2 * np.pi * 1700 * t) + rng.uniform(-0.6, 0.6, m)) * np.exp(-t * 90)

    def shaker(largo=0.07):
        m = int(largo * FS)
        ruido = rng.uniform(-1, 1, m)
        ruido = np.diff(np.concatenate([[0], ruido]))  # quita graves
        return ruido * env_adsr(m, 0.01, 0.03, 0.0, 0.02)

    # patrón de bossa: bajo en 1 y 3 (con quinta), piano sincopado, aro en clave
    piano_toques = [(0, 0.75), (1.5, 0.5), (2.5, 0.75), (3.5, 0.5)]
    clave = [0, 1.5, 3, 4 + 1, 4 + 2.5]  # clave de dos compases
    for c, (_, bajo, voces) in enumerate(FORMA):
        base = c * COMPAS
        fb = hz(bajo)
        poner(base, contrabajo(fb, NEGRA * 1.4), 0.55)
        poner(base + 1.5 * NEGRA, contrabajo(fb * 1.5, NEGRA * 0.45), 0.35)
        poner(base + 2 * NEGRA, contrabajo(fb * 1.5, NEGRA * 1.4), 0.45)
        poner(base + 3.5 * NEGRA, contrabajo(fb, NEGRA * 0.45), 0.35)
        for t, d in piano_toques:
            for k, v in enumerate(voces):
                poner(base + t * NEGRA + k * 0.006, piano(hz(v), d * NEGRA), 0.075, pan=-0.35)
        for k in range(8):
            poner(base + k * NEGRA / 2, shaker(), 0.10 if k % 2 else 0.06, pan=0.4)
        for t in clave:
            if (c % 2) == (0 if t < 4 else 1):
                poner(base + (t % 4) * NEGRA, aro(), 0.12, pan=0.2)

    for ini, d, nota in melodia():
        poner(ini, vibrafono(hz(nota), d * 0.95), 0.26, pan=0.15)

    # sala: dos ecos cruzados suaves
    for retraso, g in ((0.11, 0.22), (0.23, 0.14)):
        r = int(retraso * FS)
        izq2, der2 = izq.copy(), der.copy()
        izq[r:] += g * der2[:-r]
        der[r:] += g * izq2[:-r]

    est = np.stack([izq, der], axis=1)
    est /= np.max(np.abs(est))
    est = np.tanh(1.6 * est) / np.tanh(1.6) * 0.89
    fin = int(1.5 * FS)  # cola final con desvanecido
    est[-fin:] *= np.linspace(1, 0, fin)[:, None]
    with wave.open(salida, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(FS)
        w.writeframes((est * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    main(sys.argv[1])
