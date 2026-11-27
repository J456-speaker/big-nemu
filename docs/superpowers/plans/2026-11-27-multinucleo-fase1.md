# Big Nemu multinúcleo, fase 1 (libretro + NES + SNES) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Big Nemu corre GB, GBC, GBA, NES y SNES cargando núcleos libretro, con la misma experiencia de la v2.7 (sale como v2.9).

**Architecture:** Una clase `Nucleo` (src/emu/Nucleo.{h,cpp}) carga una librería libretro con `SDL_LoadObject` y ofrece la misma forma que hoy tiene `Emulador`, así `App` cambia poco. Una tabla fija decide qué núcleo usa cada `Consola`. Los núcleos se compilan desde sus fuentes de GitHub con un script y viajan en `Nucleos/` junto al programa. El N64 (OpenGL) queda para la fase 2, con su propio plan.

**Tech Stack:** C++17, SDL 3.4.20, Dear ImGui, CMake + Ninja, MinGW, libretro.h (libretro-common), núcleos mGBA 0.10.5 (BUILD_LIBRETRO), FCEUmm, Snes9x; doctest.

**Spec:** docs/superpowers/specs/2026-11-27-multinucleo-design.md

## Global Constraints

- Gratis, sin cobros; código publicable bajo GPL 3 (archivo `LICENSE` en la raíz). Snes9x solo con distribución gratuita.
- El jugador no instala nada: los núcleos van en `Nucleos/` (Windows: junto a BigNemu.exe; Mac: `Contents/Resources/Nucleos`; Linux de pruebas: `build-linux/Nucleos`).
- Nombres de archivo de núcleo: `mgba_libretro`, `fceumm_libretro`, `snes9x_libretro` + `.dll` / `.dylib` / `.so`.
- Partidas en `Partidas/<id>.sav` con el mismo formato de la v2.7; estados en `Estados/` como hoy.
- Un núcleo que falta o un juego que no abre muestra un aviso y vuelve a la biblioteca; nunca cierra el programa.
- Audio: cola objetivo de `Ritmo` (50 ms) sin cambios; la frecuencia de entrada del stream es la del núcleo.
- Todo texto visible pasa por `T()`/`Tm()` y tiene traducción al inglés en `Idioma.cpp`.
- Versión `2.9` en `src/version.h`; nombre `Big Nemu`.

## Review Focus

1. Un .zip con un .nes o .sfc dentro: se reconoce y abre igual que un .gba en zip.
2. SNES con cabecera de copiadora de 512 bytes (.smc): se reconoce y el núcleo lo arranca.
3. Partida .sav de GBA hecha con la v2.7 (mGBA enlazado): carga en el núcleo libretro sin perder datos.
4. Ajustes guardados por la v2.7 (teclas de 10 botones): siguen funcionando como tabla de GB/GBC/GBA.
5. Falta `Nucleos/snes9x_libretro.dll`: abrir un juego de SNES avisa con el nombre de la consola y la biblioteca sigue usable.

---

### Task 1: Reconocer NES y SNES

**Files:**
- Modify: `src/core/Rom.h`, `src/core/Rom.cpp`
- Test: `tests/test_rom.cpp`, fixtures nuevas en `tests/fixtures/` (copiadas por `scripts/deps.sh` a `third_party/roms/`)

**Interfaces:**
- Produces: `enum class Consola { GB, GBC, GBA, NES, SNES, N64 };` `nombreConsola()` devuelve "NES", "Super Nintendo", "Nintendo 64". `RomCargada.extension` conserva la extensión real (".nes", ".sfc", ".smc").

- [ ] **Step 1: Escribir las pruebas que fallan**
  - `rom: NES por cabecera iNES` — bytes `4E 45 53 1A` + 16 KB → `Consola::NES`, título = nombre del archivo sin extensión.
  - `rom: SNES LoROM .sfc` — 512 KB con cabecera interna válida en 0x7FC0 (título ASCII 21 bytes, checksum + complemento == 0xFFFF en 0x7FDC) → `Consola::SNES`, título de la cabecera recortado.
  - `rom: SNES .smc con 512 bytes de copiadora` — mismo contenido con 512 bytes delante → `Consola::SNES`.
  - `rom: .sfc sin cabecera válida igual se acepta por extensión` → `Consola::SNES`.
  - `rom: zip con .nes dentro` → `Consola::NES`.
  - `rom: nombres de consola` amplía con los tres nuevos.
- [ ] **Step 2:** `cmake --build build-linux && ./build-linux/pruebas -tc="rom*"` → Expected: FAIL (NES/SNES no existen).
- [ ] **Step 3: Implementar** en `cargarRom`: NES por magia iNES sin importar extensión; SNES si la extensión es .sfc/.smc, quitando 512 bytes cuando `tamaño % 1024 == 512` solo para leer el título (los `datos` se pasan intactos al núcleo); título de cabecera en 0x7FC0 (LoROM) o 0xFFC0 (HiROM), el que tenga checksum válido, si no el nombre de archivo. Zip: aceptar entradas .nes/.sfc/.smc además de las actuales. N64 se agrega al enum ahora pero su detección va en la fase 2.
- [ ] **Step 4:** mismas pruebas → PASS; suite completa → PASS.
- [ ] **Step 5:** commit `rom: reconoce NES y SNES`.

### Task 2: Compilar los núcleos

**Files:**
- Create: `scripts/nucleos.sh` (uso: `nucleos.sh linux|windows|macos <carpeta-salida>`), `third_party/libretro.h` (copiado de libretro-common por `deps.sh`)
- Modify: `scripts/deps.sh` (clona `libretro/libretro-fceumm`, `libretro/snes9x`, `libretro/libretro-common` con `--depth 1`), `scripts/build-linux.sh`, `scripts/build-windows.sh`, `scripts/build-macos.sh`, `Compilar en Mac.command`

**Interfaces:**
- Produces: `build-linux/Nucleos/{mgba,fceumm,snes9x}_libretro.so`, `build-windows/Nucleos/*.dll` (estáticos respecto de libgcc/libstdc++), en Mac `*.dylib` dentro del bundle.

- [ ] **Step 1:** mGBA libretro: `cmake -S third_party/mgba -DBUILD_LIBRETRO=ON -DLIBMGBA_ONLY=OFF -DBUILD_QT=OFF -DBUILD_SDL=OFF` con las mismas opciones apagadas de `_mgba.sh`; FCEUmm y Snes9x: `make -f Makefile.libretro platform=unix|win|osx` (Snes9x en `snes9x/libretro`), con `CC/CXX` de MinGW para Windows y `-static-libgcc -static-libstdc++` en `LDFLAGS`.
- [ ] **Step 2:** Verificar: `for f in build-linux/Nucleos/*.so; do nm -D $f | grep -q " T retro_run" && echo ok $f; done` → Expected: 3 líneas ok. Para Windows: `x86_64-w64-mingw32-objdump -p build-windows/Nucleos/*.dll | grep -c "DLL Name: libstdc"` → Expected: 0.
- [ ] **Step 3:** `CMakeLists.txt`: copiar `Nucleos/` al bundle de Mac (como Tema/Incluidos); definir `PRUEBAS_NUCLEOS="${CMAKE_BINARY_DIR}/Nucleos"` para el target `pruebas`.
- [ ] **Step 4:** commit `scripts: compila núcleos libretro (mGBA, FCEUmm, Snes9x)`.

### Task 3: Clase Nucleo

**Files:**
- Create: `src/emu/Nucleo.h`, `src/emu/Nucleo.cpp`, `src/emu/Nucleos.h`, `src/emu/Nucleos.cpp`
- Test: `tests/test_nucleo.cpp` (reemplaza `tests/test_emulador.cpp`; mismos casos)

**Interfaces:**
- Produces:
  - `enum Boton : uint32_t` con los 16 botones RetroPad en el orden de `RETRO_DEVICE_ID_JOYPAD_*` (B=0, Y, Select, Start, Arriba, Abajo, Izquierda, Derecha, A, X, L, R, L2, R2, L3, R3), cada uno como bit `1u << id`.
  - `struct InfoNucleo { std::string nombre, version; };`
  - `class Nucleo` con: `static std::unique_ptr<Nucleo> abrir(const std::filesystem::path& libreria, const RomCargada& rom, const std::filesystem::path& rutaSav, std::string& error);` `void ejecutarCuadro(uint32_t botones);` `const uint32_t* imagen() const;` (siempre XBGR8888) `int ancho() const; int alto() const;` `size_t leerAudio(int16_t* destino, size_t maxCuadros);` `int frecuenciaAudio() const;` `bool guardarEstado(const fs::path&); bool cargarEstado(const fs::path&); void reiniciar(); void guardarPartida(); double cuadrosPorSegundo() const; InfoNucleo info() const;`
  - `Nucleos.h`: `const char* archivoNucleo(Consola c);` (`"mgba_libretro"` etc., sin extensión) `std::filesystem::path rutaNucleo(const std::filesystem::path& carpeta, Consola c);` (agrega `.dll/.dylib/.so` según plataforma).
- Consumes: `RomCargada`, `Consola` (Task 1).

- [ ] **Step 1: Pruebas que fallan** (mismos nombres que test_emulador con prefijo `nucleo:`): GBA 240x160 y GB 160x144 con más de 1 color tras 120 cuadros; audio con `frecuenciaAudio() > 0` y muestras distintas de cero en `tono.gb`; estado guardado y cargado vuelve al mismo cuadro (imagen idéntica tras 30 cuadros); estado inexistente devuelve false; la partida de `sram.gba` se escribe al cerrar en ruta con acentos y se vuelve a leer al abrir; **la .sav escrita por la v2.7 (fixture `sram-v27.sav`, generada con el `Emulador` actual antes de borrarlo) se carga y el juego la ve**; `nucleo: librería inexistente da error legible` (error contiene el nombre del archivo); NES (`nestest.nes` de christopherpow/nes-test-roms) produce 256x240; SNES (un .sfc de PeterLemon/SNES) produce 256x224 o 256x239.
- [ ] **Step 2:** `./build-linux/pruebas -tc="nucleo*"` → Expected: FAIL (no compila Nucleo).
- [ ] **Step 3: Implementar.** Un solo `Nucleo` activo a la vez: los callbacks libretro son funciones libres que usan un puntero estático al activo. Entorno: atender `GET_SYSTEM_DIRECTORY`/`GET_SAVE_DIRECTORY` (carpeta temporal de datos), `SET_PIXEL_FORMAT` (aceptar los tres), `GET_VARIABLE` con tabla de valores de Big Nemu (mGBA: `mgba_use_bios=OFF`, `mgba_sgb_borders=OFF`; resto: valor predeterminado del núcleo), `GET_VARIABLE_UPDATE` = false, `GET_LOG_INTERFACE`, `SET_INPUT_DESCRIPTORS`/`SET_CONTROLLER_INFO` aceptados sin uso; lo demás devuelve false. Imagen: convertir RGB565/0RGB1555/XRGB8888 a XBGR8888 respetando `pitch`; tamaño según el último cuadro. Audio: cola interna estéreo; `audio_sample` y `audio_sample_batch`. Partida: tras `retro_load_game`, si existe `rutaSav` copiar al bloque `RETRO_MEMORY_SAVE_RAM`; `guardarPartida()` escribe el bloque solo si cambió, con escritura a archivo temporal y renombrado; el destructor guarda y llama `retro_unload_game`/`retro_deinit` y `SDL_UnloadObject`. Si no se puede crear la carpeta o el archivo de partida, `abrir` devuelve error (como hoy).
- [ ] **Step 4:** `./build-linux/pruebas` → PASS completa.
- [ ] **Step 5:** commit `emu: Nucleo libretro`.

### Task 4: App usa Nucleo y se va libmgba enlazado

**Files:**
- Modify: `src/app/App.cpp`, `src/core/Info.cpp`, `CMakeLists.txt`, `scripts/_mgba.sh` (se elimina si nada más lo usa), `scripts/empaquetar.sh`, `scripts/empaquetar-macos.sh`
- Delete: `src/emu/Emulador.{h,cpp}`, `tests/test_emulador.cpp`

**Interfaces:**
- Consumes: `Nucleo`, `rutaNucleo` (Task 3).
- Produces: `infoPrograma()` acepta `const std::vector<std::pair<Consola, InfoNucleo>>&` con los núcleos encontrados (App los lee una vez al iniciar abriendo cada librería con `retro_get_system_info`, sin cargar juego: función libre `std::optional<InfoNucleo> leerInfoNucleo(const fs::path& libreria)` en Nucleo.h).

- [ ] **Step 1:** Ajustar `tests/test_info.cpp`: con lista `{GBA, {"mGBA","0.10.5"}}, {NES, {"FCEUmm","…"}}, {SNES, {"Snes9x","…"}}` las filas son `Núcleo GB / GBC / GBA = mGBA 0.10.5`, `Núcleo NES = FCEUmm <versión>`, `Núcleo SNES = Snes9x <versión>`, `Núcleo N64 = Mupen64Plus-Next (llega en la versión 3)`; sin núcleo para una consola la fila dice `no encontrado`; `Consolas` = "Game Boy, Game Boy Color, Game Boy Advance, NES y Super Nintendo"; `Formatos` = ".gba, .gb, .gbc, .nes, .sfc, .smc y .zip". Correr → FAIL.
- [ ] **Step 2:** Implementar `infoPrograma` y `leerInfoNucleo`; App: `emu_` pasa a `std::unique_ptr<Nucleo>`, se abre con `rutaNucleo(base_/"Nucleos", rom->consola)`; si falla, aviso `Tm("No se pudo abrir el juego: " + err)` y queda en la biblioteca. Audio: al abrir, `SDL_SetAudioStreamFormat(audio_, &{S16, 2, emu_->frecuenciaAudio()}, nullptr)` y la cuenta de cola usa esa frecuencia. Quitar `mgba` del enlace de `emucore` y de `CMakeLists.txt`; `empaquetar*.sh` copian `Nucleos/` y las licencias de FCEUmm (GPL 2), Snes9x (licencia propia) y mGBA (MPL 2) a `LICENCIAS.txt`; agregar `LICENSE` (GPL 3) en la raíz.
- [ ] **Step 3:** `./build-linux/pruebas` → PASS. Captura: `xvfb-run ./build-linux/Emulador --captura juego /tmp/j.bmp --datos /tmp/d --agregar third_party/roms/hello.gba` y otra con `nestest.nes` → Expected: el juego se ve en el panel (revisar las imágenes).
- [ ] **Step 4:** Windows: `bash scripts/build-windows.sh && bash scripts/empaquetar.sh` → Expected: zip con `Big Nemu/BigNemu.exe` y `Big Nemu/Nucleos/*.dll` (3).
- [ ] **Step 5:** commit `app: juega con núcleos libretro`.

### Task 5: Controles por consola

**Files:**
- Modify: `src/settings/Ajustes.{h,cpp}`, `src/input/Controles.{h,cpp}`, `src/ui/VistaAjustes.cpp`, `src/core/Idioma.cpp`
- Test: `tests/test_ajustes.cpp`, `tests/test_controles.cpp` (nuevo)

**Interfaces:**
- Consumes: `Boton` de 16 bits (Task 3).
- Produces: `const std::vector<std::string>& botonesDeConsola(Consola c);` (nombres visibles: GB/GBC `A B Select Start ↑ ↓ ← →`; GBA suma `L R`; NES igual que GB; SNES suma `X Y L R`). `struct Ajustes` gana `std::map<std::string, std::map<std::string,int>> teclasPorGrupo;` y `botonesControlPorGrupo` con grupos `"gameboy"`, `"nes"`, `"snes"`; `const char* grupoControles(Consola c);` `uint32_t botonesDesde(const Ajustes&, Consola, const bool* teclado, const std::vector<SDL_Gamepad*>&);`

- [ ] **Step 1: Pruebas que fallan:** ajustes de la v2.7 (`"teclas"` y `"botonesControl"` sueltos en el json) se cargan como grupo `gameboy` y el resto toma los valores predeterminados; guardar y cargar conserva los tres grupos; con teclado `Z` presionado en SNES el resultado tiene el bit de B (`1u << 0`) y en GB también el de B (mismo mapeo de Big Nemu: Z = B, X = A, A = Y, S = X, Q = L, W = R, Enter = Start, Backspace = Select, flechas); control: `SDL_GAMEPAD_BUTTON_SOUTH` → B de RetroPad en NES/SNES/GB (Nintendo: abajo = B, derecha = A).
- [ ] **Step 2:** correr → FAIL. **Step 3:** implementar; pantalla Controles con un combo "Consola" (Game Boy / NES / Super Nintendo) arriba de la lista de botones. **Step 4:** PASS + captura de Ajustes > Controles. **Step 5:** commit `controles: tabla por consola`.

### Task 6: Biblioteca de cinco consolas y v2.9

**Files:**
- Modify: `src/ui/VistaBiblioteca.cpp`, `src/ui/Vistas.h`, `src/app/App.cpp` (filtros del diálogo, extensiones al soltar archivos), `src/library/Biblioteca.{h,cpp}` (serializar las consolas nuevas), `src/core/Idioma.cpp`, `src/version.h`, `dist/LEEME.txt`, `dist/LEEME-MAC.txt`, `dist/LICENCIAS.txt`
- Test: `tests/test_biblioteca.cpp`

**Interfaces:**
- Consumes: `Consola` (Task 1).
- Produces: `std::vector<Juego> Biblioteca::listar(const std::string& filtro, Orden orden, std::optional<Consola> consola = std::nullopt) const;`

- [ ] **Step 1: Pruebas que fallan:** agregar un .nes y un .sfc y releer `biblioteca.json` conserva su consola; `listar("", Orden::Nombre, Consola::NES)` devuelve solo el de NES; un `biblioteca.json` de la v2.7 se lee sin cambios.
- [ ] **Step 2:** FAIL. **Step 3:** implementar; filtro como combo "Todas / Game Boy / GBC / GBA / NES / SNES" junto a Buscar (cabe en la barra a 1100 px; si no, reducir el ancho de Buscar); `colorConsola` e imagen `consola-nes|snes` por consola; filtros de diálogo con `nes;sfc;smc`; versión `2.9`; LEEME con consolas y formatos nuevos. **Step 4:** PASS + capturas de biblioteca con juegos de las cinco consolas en ES y EN, y de Acerca de. **Step 5:** commit `v2.9: NES y SNES`.

### Task 7: Paquetes y Mac

**Files:**
- Modify: `Compilar en Mac.command`, `scripts/build-macos.sh`, `LEEME-COMPILAR-MAC.txt`

- [ ] **Step 1:** El script de Mac compila los tres núcleos con `platform=osx` (arquitectura nativa de la Mac) y los firma ad hoc junto con la app (`codesign --force -s - Nucleos/*.dylib` antes de firmar la app).
- [ ] **Step 2:** `bash -n "Compilar en Mac.command"` → sin errores; revisar que las rutas con espacios estén entre comillas.
- [ ] **Step 3:** Paquete Windows final `dist/BigNemu-v2.9.zip`; prueba de humo imposible en este entorno (Wine falla), se anota para que Esteban pruebe con un juego de cada consola.
- [ ] **Step 4:** commit `mac: núcleos en la app`.

### Task 8: Carpetas personalizadas (pedido de Esteban, 2026-11-27)

Decisión de Claude (Esteban dejó elegir): se crea con **clic derecho en un espacio vacío de la biblioteca → "Nueva carpeta..."** y también con un chip **"+ Carpeta"** al final de la fila de carpetas, para quien use control o no conozca el clic derecho. Cada juego está en una carpeta o en ninguna, como en el explorador de archivos.

**Files:**
- Modify: `src/library/Biblioteca.{h,cpp}`, `src/ui/VistaBiblioteca.cpp`, `src/ui/Vistas.h`, `src/app/App.cpp`, `src/core/Idioma.cpp`
- Test: `tests/test_carpetas.cpp`

**Interfaces:**
- Produces: `Juego.carpeta` (`std::string`, vacío = sin carpeta); `Resultado Biblioteca::crearCarpeta(const std::string& nombre);` `bool renombrarCarpeta(const std::string& vieja, const std::string& nueva);` `bool borrarCarpeta(const std::string& nombre);` (los juegos quedan sin carpeta, no se borran) `bool moverACarpeta(const std::string& id, const std::string& carpeta);` `const std::vector<std::string>& carpetas() const;` `listar(filtro, orden, consola, std::optional<std::string> carpeta)`.

- [ ] **Step 1: Pruebas que fallan:** crear dos carpetas y releer el json las conserva en orden, aunque estén vacías; nombre vacío, solo espacios o repetido (sin importar mayúsculas) se rechaza con error legible; mover un juego y listar por carpeta lo devuelve solo a él; renombrar mueve sus juegos; borrar deja los juegos en la biblioteca sin carpeta; un `biblioteca.json` de la v2.8 (sin carpetas) se lee igual.
- [ ] **Step 2:** FAIL. **Step 3:** implementar; fila de chips bajo la barra: "Todos" + carpetas + "+ Carpeta"; clic derecho en un chip: Renombrar / Borrar carpeta; menú del juego: "Mover a carpeta" con submenú (y "Sacar de la carpeta"); popup modal para escribir el nombre. **Step 4:** PASS + capturas. **Step 5:** commit `biblioteca: carpetas personalizadas`.
