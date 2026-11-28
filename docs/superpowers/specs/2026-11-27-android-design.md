# Diseño: Big Nemu para Android

Fecha: 2026-11-27 · Estado: borrador para aprobación de Esteban

## Intención
Llevar Big Nemu a celulares Android con la misma experiencia de la PC: biblioteca con portadas y carpetas, fondos, música, idiomas, y jugar con controles táctiles o con un control Bluetooth. Gratis, sin cobros, repartido como APK descargable.

## Decisiones de Esteban
- Consolas en Android: GB, GBC, GBA, NES y SNES (sin N64).
- El APK lo arma GitHub solo (GitHub Actions) en el repositorio público `J456-speaker/big-nemu`.
- Se reparte como APK descargable (página de "Releases" de GitHub). Sin Google Play por ahora.
- Una sola app: el jugador no instala RetroArch ni nada más.

## Metas
- Mismo código de la PC (SDL 3 + Dear ImGui + núcleos libretro) compilado para Android; lo que se mejore en un lado llega al otro.
- Controles táctiles encima del juego, distintos por consola: cruceta, A/B, Start/Select; GBA suma L/R; SNES suma X/Y/L/R. Botones semitransparentes, con vibración corta al tocar.
- Si se conecta un control Bluetooth, los botones táctiles se esconden solos (y vuelven al desconectarlo).
- Biblioteca usable con el dedo: tarjetas grandes, tocar para abrir, mantener presionado para el menú (portada, carpeta, eliminar), arrastrar a carpetas.
- Agregar juegos con el selector de archivos de Android (también .zip). Las portadas y fondos propios, igual.
- Pausa con un botón táctil en la pantalla de juego (guardar/cargar estado, reiniciar, volver).
- El juego se ve horizontal; la biblioteca funciona en vertical y horizontal.
- Partidas y estados se guardan solos al salir de la app o al cambiar a otra (Android puede cerrar la app en segundo plano).

## No metas
- N64 y DS. Google Play. Juego en línea. Sincronizar partidas con la PC (más adelante se podría).

## Anti-metas
- Que el jugador tenga que instalar otra app o dar permisos de "todos los archivos".
- Perder una partida porque Android cerró la app.
- Botones táctiles tan chicos o mal puestos que tapen el juego o no se puedan tocar.

## Restricciones
- Android 8.0 o más nuevo, procesadores arm64 (casi todos los celulares desde 2017).
- Desde el entorno de Claude no se alcanzan el SDK, NDK ni Gradle: todo se compila en GitHub Actions. Claude revisa el resultado de cada compilación por la API pública de GitHub; las pruebas en celular las hace Esteban.
- APK firmado con una llave propia de Big Nemu guardada como secreto del repositorio (Claude prepara el paso; Esteban pega la llave en GitHub una vez), para que las actualizaciones se instalen encima sin borrar nada.

## Enfoques considerados
1. **El mismo Big Nemu sobre SDL en Android (elegido).** Se reutiliza casi todo; lo nuevo es la capa táctil, el acomodo de pantalla y el acceso a archivos.
2. App nativa de Android (Kotlin) con los núcleos por JNI: se vería más "de Android", pero hay que rehacer toda la interfaz y mantener dos programas.
3. RetroArch por detrás: obliga a instalarlo y se pierde el diseño de Big Nemu.

## Cómo se construye (decisiones de Claude)
- **Proyecto Android:** carpeta `android/` basada en el proyecto de ejemplo de SDL 3 (Gradle + CMake). La actividad es la de SDL; Big Nemu entra por `SDL_main` como en la PC.
- **Núcleos:** mGBA (CMake con el NDK), FCEUmm y Snes9x (`ndk-build` con sus `jni/Android.mk`), compilados en GitHub Actions para arm64-v8a y puestos en `jniLibs` con nombre `lib<núcleo>.so`. `rutaNucleo` en Android devuelve ese nombre y `SDL_LoadObject` lo encuentra dentro del APK.
- **Tema e Incluidos:** van como assets del APK; al primer arranque (y al cambiar de versión) se copian a la carpeta interna de la app, así el resto del código sigue usando rutas normales.
- **Datos:** `SDL_GetPrefPath` (carpeta interna de la app). Importar desde PC queda para después.
- **Archivos del jugador:** `SDL_ShowOpenFileDialog` abre el selector de Android; el juego elegido se lee con `SDL_IOFromFile` (entiende `content://`) y se copia a la biblioteca, como hoy.
- **Toque:** ImGui recibe los toques como mouse. Los controles táctiles son una capa propia dibujada con ImGui en la pantalla de juego, con soporte de varios dedos a la vez (eventos `SDL_EVENT_FINGER_*`), que produce los mismos bits RetroPad que el teclado.
- **Ciclo de vida:** en `SDL_EVENT_WILL_ENTER_BACKGROUND` se guarda la partida y un estado automático, y se pausa el audio.
- **Escala:** la interfaz usa la densidad de pantalla de Android (`SDL_GetDisplayContentScale`) para que todo tenga tamaño de dedo.
- **Firma y versiones:** `versionCode` sube en cada compilación; las versiones etiquetadas (`v3.1-android`, etc.) publican el APK en Releases.

## Orden de trabajo
1. Compilación en GitHub Actions: APK que abre la biblioteca (sin núcleos).
2. Núcleos para Android y jugar con teclado/control Bluetooth.
3. Controles táctiles y pausa táctil.
4. Biblioteca cómoda para el dedo, selector de archivos y guardado al salir.
5. Firma, Release y prueba de Esteban en su celular.

## Pruebas
- Las pruebas de siempre (Linux) siguen pasando: el código compartido no se rompe.
- Pruebas nuevas de la capa táctil (qué botón toca cada punto, varios dedos) en Linux.
- GitHub Actions compila en cada cambio; Claude revisa que termine bien.
- Esteban prueba el APK en su celular: un juego de cada consola, controles táctiles y un control Bluetooth si tiene.

## Queda a criterio del constructor
Distribución exacta de los botones táctiles (con medidas en la prueba), nombres internos, versión mínima de cada herramienta en GitHub Actions.
