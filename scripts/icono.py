# Genera un ícono original (un cartucho estilizado) en varios tamaños.
import sys
from PIL import Image, ImageDraw

def dibujar(t):
    s = 4  # sobremuestreo
    T = t * s
    im = Image.new("RGBA", (T, T), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = T * 0.10
    # cuerpo del cartucho con esquina recortada arriba a la derecha
    x0, y0, x1, y1 = m, m * 0.6, T - m, T - m * 0.6
    c = T * 0.18
    d.rounded_rectangle([x0, y0, x1, y1], radius=T * 0.08, fill=(108, 79, 200, 255))
    d.polygon([(x1 - c, y0 - 1), (x1 + 1, y0 - 1), (x1 + 1, y0 + c)], fill=(0, 0, 0, 0))
    # etiqueta
    lx0, ly0, lx1, ly1 = x0 + T * 0.10, y0 + T * 0.14, x1 - T * 0.10, y0 + T * 0.56
    d.rounded_rectangle([lx0, ly0, lx1, ly1], radius=T * 0.04, fill=(242, 240, 247, 255))
    # "pantalla" en la etiqueta
    d.rounded_rectangle([lx0 + T * 0.06, ly0 + T * 0.06, lx1 - T * 0.06, ly1 - T * 0.06], radius=T * 0.03,
                        fill=(31, 163, 154, 255))
    # contactos abajo
    n = 7
    ancho = (x1 - x0 - T * 0.2) / (n * 2 - 1)
    for i in range(n):
        cx = x0 + T * 0.1 + i * 2 * ancho
        d.rectangle([cx, y1 - T * 0.14, cx + ancho, y1 - T * 0.04], fill=(235, 200, 90, 255))
    return im.resize((t, t), Image.LANCZOS)

salida_ico, salida_png = sys.argv[1], sys.argv[2]
grande = dibujar(256)
grande.save(salida_png)
grande.save(salida_ico, sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
