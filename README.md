# Big Nemu

Emulador gratuito y fácil de usar para Game Boy, Game Boy Color, Game Boy Advance, NES, Super Nintendo y Nintendo 64, con una biblioteca de juegos con portadas, carpetas, fondos animados y música.

- **Windows y Mac:** GB, GBC, GBA, NES, SNES y N64.
- **Android (en camino):** GB, GBC, GBA, NES y SNES.

Big Nemu es gratis para siempre, sin cobros ni microtransacciones. No incluye juegos comerciales: cada quien usa los suyos.

## Núcleos

Big Nemu carga núcleos [libretro](https://www.libretro.com):

| Consolas | Núcleo | Licencia |
|---|---|---|
| GB, GBC, GBA | mGBA | MPL 2.0 |
| NES | FCEUmm | GPL 2 |
| SNES | Snes9x | No comercial |
| N64 | Mupen64Plus-Next | GPL 2 |

## Compilar

- Windows (desde Linux, con MinGW): `bash scripts/build-windows.sh && bash scripts/empaquetar.sh`
- Mac: doble clic en `Compilar en Mac.command`
- Linux (pruebas): `bash scripts/build-linux.sh`

## Licencia

Big Nemu se distribuye bajo la [GNU GPL v3](LICENSE). Las licencias de cada componente están en `dist/LICENCIAS.txt` y `dist/Licencias/`.
