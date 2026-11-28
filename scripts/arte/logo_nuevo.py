"""Logo de Big Nemu a partir de los dibujos de Esteban (fondo blanco):
  arte-original/big-nemu-icono-original.png  -> ícono cuadrado (logo de la barra y del programa)
  arte-original/big-nemu-letras-original.png -> letras "BIG NEMU" que van al lado del ícono
El blanco que toca el borde se vuelve transparente (los bordes suaves se conservan).
Uso: python3 scripts/arte/logo_nuevo.py"""
import numpy as np
from PIL import Image
from scipy import ndimage


def sin_fondo(ruta):
    a = np.asarray(Image.open(ruta).convert("RGB")).astype(float)
    blanco = a.min(axis=2) > 235
    etiquetas, _ = ndimage.label(blanco)
    bordes = set(np.unique(np.concatenate([etiquetas[0], etiquetas[-1], etiquetas[:, 0], etiquetas[:, -1]])))
    fondo = np.isin(etiquetas, [e for e in bordes if e])
    anillo = ndimage.binary_dilation(fondo, iterations=2) & ~fondo
    alfa = np.ones(a.shape[:2])
    alfa[fondo] = 0
    # "color a transparencia" contra blanco solo en el borde, para que no quede un halo
    al = (255 - a[anillo]).max(axis=1) / 255
    alfa[anillo] = al
    rgb = a.copy()
    seguro = np.maximum(al, 1e-3)[:, None]
    rgb[anillo] = np.clip((a[anillo] - 255 * (1 - seguro)) / seguro, 0, 255)
    im = Image.fromarray(np.dstack([rgb, alfa * 255]).astype(np.uint8), "RGBA")
    # recorta al dibujo más grande (se ignoran puntitos sueltos)
    solido = alfa > 0.1
    et, n = ndimage.label(solido)
    tam = ndimage.sum(solido, et, range(1, n + 1))
    grandes = np.isin(et, [i + 1 for i, t in enumerate(tam) if t > 200])
    ys, xs = np.nonzero(grandes)
    return im.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))


icono = sin_fondo("arte-original/big-nemu-icono-original.png")
letras = sin_fondo("arte-original/big-nemu-letras-original.png")
lado = max(icono.size)
cuadro = Image.new("RGBA", (lado, lado), (0, 0, 0, 0))
cuadro.paste(icono, ((lado - icono.width) // 2, (lado - icono.height) // 2), icono)
cuadro.resize((256, 256), Image.LANCZOS).save("dist/Tema/logo.png")
cuadro.resize((256, 256), Image.LANCZOS).save("dist/Tema/icono.png")
cuadro.resize((256, 256), Image.LANCZOS).save(
    "src/app/icono.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
cuadro.resize((1024, 1024), Image.LANCZOS).save("src/app/icono.icns")
alto = 120
letras.resize((round(letras.width * alto / letras.height), alto), Image.LANCZOS).save("dist/Tema/letras.png")
print("ícono", icono.size, "letras", letras.size)
