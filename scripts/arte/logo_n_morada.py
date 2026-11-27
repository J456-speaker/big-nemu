"""Pinta la N roja del logo de Esteban de morado azulado (los bordes suaves también).
Uso: python3 scripts/arte/logo_n_morada.py <entrada.png> <salida.png>"""
import colorsys
import sys

import numpy as np
from PIL import Image

MORADO = np.array([150, 100, 255], float)  # morado azulado

im = np.asarray(Image.open(sys.argv[1]).convert("RGBA")).astype(float)
rgb = im[..., :3]
hsv = np.vectorize(lambda r, g, b: colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)[0])(rgb[..., 0], rgb[..., 1], rgb[..., 2])
sat = (rgb.max(axis=2) - rgb.min(axis=2)) / np.maximum(rgb.max(axis=2), 1)
rojizo = ((hsv > 0.70) | (hsv < 0.06)) & (sat > 0.3) & (im[..., 3] > 0)
puros = rojizo & (rgb[..., 0] > 200) & (rgb[..., 1] < 80)
ROJO = rgb[puros].mean(axis=0)
FONDO_R = 63.0  # rojo del azul del círculo
w = np.clip((rgb[..., 0] - FONDO_R) / (ROJO[0] - FONDO_R), 0, 1) * rojizo
rgb += w[..., None] * (MORADO - ROJO)
im[..., :3] = np.clip(rgb, 0, 255)
Image.fromarray(im.astype(np.uint8), "RGBA").save(sys.argv[2])
print("rojo promedio", ROJO.round(), "pixeles cambiados", int((w > 0).sum()))
