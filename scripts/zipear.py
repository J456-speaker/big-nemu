"""Crea un .zip con nombres UTF-8 marcados (el Explorador de Windows muestra bien los acentos).
Uso: zipear.py <carpeta-base> <subcarpeta> <salida.zip>"""
import os, sys, zipfile
base, sub, salida = sys.argv[1:4]
with zipfile.ZipFile(salida, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for raiz, _, archivos in os.walk(os.path.join(base, sub)):
        for a in sorted(archivos):
            ruta = os.path.join(raiz, a)
            z.write(ruta, os.path.relpath(ruta, base))
