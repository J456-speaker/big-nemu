"""Dibujos de controles (pixel art de Esteban) para el aviso de control conectado.
Quita el fondo (negro o transparente que toca el borde), agrega un contorno claro de 1 píxel
para que los controles negros se vean sobre el panel oscuro, y agranda x8 sin suavizar.
Uso: python3 scripts/arte/controles_pixel.py"""
import numpy as np
from PIL import Image
from scipy import ndimage

ESCALA = 8
CONTORNO = (205, 200, 230, 255)
ARCHIVOS = {
    "arte-original/control-xbox.png": "dist/Tema/control-xbox.png",
    "arte-original/control-ps5.png": "dist/Tema/control-playstation.png",
    "arte-original/control-switch-pro.png": "dist/Tema/control-nintendo.png",
}

for origen, destino in ARCHIVOS.items():
    a = np.asarray(Image.open(origen).convert("RGBA")).copy()
    # Fondo: lo transparente; si el dibujo no tiene transparencia (el de PS5), el negro del borde
    vacio = a[..., 3] == 0 if (a[..., 3] == 0).any() else a[..., :3].max(axis=2) < 10
    et, _ = ndimage.label(vacio)
    borde = set(np.unique(np.concatenate([et[0], et[-1], et[:, 0], et[:, -1]]))) - {0}
    fondo = np.isin(et, list(borde))
    a[fondo] = 0
    solido = a[..., 3] > 0
    anillo = ndimage.binary_dilation(solido, structure=np.ones((3, 3))) & ~solido
    a[anillo] = CONTORNO
    ys, xs = np.nonzero(a[..., 3] > 0)
    a = a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    im = Image.fromarray(a, "RGBA")
    im.resize((im.width * ESCALA, im.height * ESCALA), Image.NEAREST).save(destino)
    print(destino, im.size)
