# Diseño: Big Nemu multinúcleo (versión 3)

Fecha: 2026-11-27 · Estado: borrador para aprobación de Esteban

## Intención
Esteban quiere que Big Nemu (antes GBUA Emulator; nombre, logo y canción cambiados en la v2.6) deje de ser solo de Game Boy y corra también NES, SNES y Nintendo 64, con la misma biblioteca y la misma experiencia fácil que ya tiene. Después vendrá una versión para celulares Android. Big Nemu se va a lanzar al público, completamente gratis, sin cobros ni microtransacciones.

## Consolas
| Consola | PC (Windows) y Mac | Android (proyecto siguiente) |
|---|---|---|
| Game Boy, Game Boy Color, Game Boy Advance | Sí | Sí |
| NES | Sí | Sí |
| SNES | Sí | Sí |
| Nintendo 64 | Sí | No |
| Nintendo DS | No (descartado por Esteban) | No |

## Metas
- Una sola biblioteca con juegos de las seis consolas. Agregar, buscar, ordenar, portadas, fondos, música, idiomas y transiciones funcionan igual que en la v2.5.
- Reconocer solo la consola de cada archivo (.gb, .gbc, .gba, .nes, .sfc, .smc, .n64, .z64, .v64, y dentro de .zip).
- Guardado automático de partidas y 4 espacios de estado por juego para todas las consolas.
- Controles por teclado y control (Xbox o genérico) con distribución predeterminada para cada consola. En N64, el stick del control funciona como stick analógico; en teclado, unas teclas lo empujan a fondo.
- Pestaña "Acerca de" con cada núcleo, su versión, su licencia y las consolas que emula.
- Las partidas guardadas de la v2.6 (y de GBUA v2.5) se siguen leyendo.

## No metas
- Nintendo DS. Juego en línea o por cable. Trucos. Tiendas o cobros de cualquier tipo.
- Descargar núcleos de internet desde el programa: vienen incluidos en el paquete.
- La versión Android: tendrá su propio diseño cuando esta termine.

## Anti-metas (fracaso aunque funcione)
- Que el jugador tenga que instalar RetroArch u otra cosa, o configurar núcleos.
- Perder partidas de la v2.5.
- Que GB, GBC o GBA vayan peor que en la v2.5 (sonido entrecortado, retraso).
- Que un juego que no arranca cierre el programa.

## Restricciones
- Gratis para siempre y con el código publicado. Snes9x prohíbe el uso comercial, así que esto es obligatorio.
- Windows 10/11 de 64 bits y macOS (Intel y Apple Silicon, compilado en la Mac de Esteban con "Compilar en Mac.command").
- Se compila desde Linux para Windows con MinGW, como hoy. Las fuentes de todos los núcleos se descargan de GitHub (confirmado que se alcanzan desde el entorno de Claude).
- Los juegos los aporta el jugador. El paquete solo incluye juegos libres (hoy, ucity).

## Enfoques considerados
1. **Frontend libretro (elegido por Esteban).** Big Nemu implementa la interfaz libretro y carga cada núcleo como una librería aparte (.dll en Windows, .dylib en Mac). Se mantiene todo el menú propio. Sumar consolas después es sumar un núcleo. Es la misma base que sirve para Android (.so).
2. Enlazar cada emulador directo en el programa, como mGBA hoy. Cada uno tiene su propia interfaz, más trabajo por consola, programa más pesado y poco reutilizable en Android.
3. Abrir los juegos en RetroArch. Rápido de hacer, pero obliga a instalar RetroArch y se pierden el menú de pausa y las transiciones.

## Núcleos
| Consolas | Núcleo | Licencia |
|---|---|---|
| GB, GBC, GBA | mGBA (versión libretro, misma 0.10.x) | MPL 2.0 |
| NES | FCEUmm | GPL 2 |
| SNES | Snes9x | No comercial (permite distribución gratuita) |
| N64 | Mupen64Plus-Next (GLideN64) | GPL 2 |

Los núcleos van en la carpeta `Nucleos/` junto al .exe (en Mac, dentro de la app). `LICENCIAS.txt` incluye la licencia de cada uno.

## Cómo se construye (decisiones de Claude, Esteban puede corregir)
- **Licencia de Big Nemu:** GPL 3, igual que RetroArch. Para publicar el código hace falta un repositorio público en GitHub a nombre de Esteban; Claude prepara todo y Esteban lo crea (desde aquí no se pueden crear repositorios).
- **Capa de núcleo:** una clase `Nucleo` reemplaza a `Emulador` con la misma forma (abrir, ejecutar cuadro, imagen, audio, guardar/cargar estado, reiniciar, guardar partida, cuadros por segundo), así `App` casi no cambia. Por dentro carga la librería con `SDL_LoadObject` y atiende las llamadas libretro (imagen en XRGB8888, RGB565 o 0RGB1555 convertida a un formato fijo; audio por lotes; botones; variables del núcleo con valores predeterminados de Big Nemu).
- **Qué núcleo usa cada juego:** tabla fija consola → núcleo. `Consola` suma `NES`, `SNES`, `N64`.
- **Reconocer consola:** NES por la cabecera `NES\x1A`; N64 por los primeros 4 bytes (z64, v64 o n64); SNES por extensión .sfc/.smc más una revisión de la cabecera interna; GB/GBC/GBA como hoy. Límite de tamaño sube a 64 MB (los juegos de N64 llegan a 64 MB).
- **Gráficos del N64:** el núcleo dibuja con OpenGL en un contexto propio fuera de pantalla; Big Nemu lee cada cuadro y lo muestra con el dibujado actual de SDL. Así el menú y las transiciones no cambian. Es más lento que dibujar directo, pero a resoluciones de N64 alcanza de sobra. Si en pruebas no alcanza, se pasa a dibujo directo.
- **Ritmo y audio:** se reutiliza `Ritmo` (cola de 50 ms) con la frecuencia que informe cada núcleo; se remuestrea a 48 kHz con `SDL_AudioStream`.
- **Controles:** el mando virtual pasa de 10 botones a 16 (se suman X, Y, L2, R2, L3, R3 de libretro) más dos sticks. Cada consola tiene su tabla de teclas predeterminada; la pantalla de Controles muestra solo los botones de la consola elegida en un selector. Lo guardado en `Ajustes` hoy se toma como la tabla de GB/GBC/GBA.
- **Partidas:** se siguen guardando en `Partidas/<id>.sav` con la memoria que expone el núcleo. Las .sav de la v2.5 tienen el mismo formato y se cargan sin conversión; se verifica con pruebas antes de lanzar. Los estados de la v2.5 se intentan cargar; si el núcleo no los acepta, aparece un aviso y el archivo se queda intacto.
- **Biblioteca:** cada tarjeta muestra la sigla y el color de su consola; se suman imágenes `consola-nes`, `consola-snes`, `consola-n64` al tema. Se agrega un filtro por consola junto a Buscar.
- **Errores:** si un núcleo falta o falla al abrir un juego, aviso amable y regreso a la biblioteca.

## Orden de trabajo
1. Capa libretro con el núcleo mGBA, igual a la v2.5 (mismas pruebas que hoy pasan).
2. NES y SNES.
3. N64 con OpenGL.
4. Versión 3.0 para Windows y Mac.
5. Android: diseño aparte, sin N64, con controles táctiles.

## Pruebas
- Pruebas unitarias actuales (76) más reconocimiento de cada formato nuevo.
- ROMs de prueba libres por consola (nes-test-roms, pruebas SNES y N64 de código abierto) en Linux con Xvfb; OpenGL por Mesa para el N64.
- Esteban prueba en su PC con juegos reales de cada consola antes del lanzamiento.

## Queda a criterio del constructor
Nombres internos, opciones de cada núcleo, el formato fijo de imagen, y cómo se arma cada núcleo con MinGW y en Mac.
