# Arma el logo y los íconos de Big Nemu a partir del dibujo de Esteban
# (arte-original/big-nemu-logo-original.png, fondo transparente).
# Uso: python3 scripts/icono.py
from PIL import Image

ORIGINAL = "arte-original/big-nemu-logo-n-morada.png"  # sale de logo_n_morada.py

im = Image.open(ORIGINAL).convert("RGBA")
im = im.crop(im.getchannel("A").point(lambda a: 255 if a > 8 else 0).getbbox())
lado = max(im.size) + 8
cuadro = Image.new("RGBA", (lado, lado), (0, 0, 0, 0))
cuadro.paste(im, ((lado - im.width) // 2, (lado - im.height) // 2), im)

cuadro.resize((256, 256), Image.LANCZOS).save("dist/Tema/logo.png")
cuadro.resize((256, 256), Image.LANCZOS).save("dist/Tema/icono.png")
cuadro.resize((256, 256), Image.LANCZOS).save(
    "src/app/icono.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
cuadro.resize((1024, 1024), Image.LANCZOS).save("src/app/icono.icns")
print("logo e íconos listos")
