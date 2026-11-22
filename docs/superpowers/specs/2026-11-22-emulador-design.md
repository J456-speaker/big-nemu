# Diseño: Emulador GBA / GB / GBC para Windows

Fecha: 2026-11-22 · Estado: aprobado por Esteban (stack técnico actualizado el mismo día)

## Intención
Esteban quiere un programa para Windows donde guarde sus juegos de Game Boy Advance, Game Boy y Game Boy Color en una biblioteca y los juegue con un clic. Lo más importante es que sea fácil de usar. Esteban no programa, así que Claude escribe todo el código y le entrega el programa listo.

## Metas
- Descargar un .zip, descomprimir y abrir `Emulador.exe`. Cero instalaciones.
- Biblioteca de juegos: agregar con un botón o arrastrando archivos, ver nombre y consola, buscar, ordenar por "jugado recientemente", eliminar.
- Jugar con doble clic. Corre GBA (.gba), GB (.gb) y GBC (.gbc), también dentro de .zip.
- Guardado del juego (.sav) automático, sin que Esteban haga nada.
- Save states: 4 espacios por juego, desde el menú de pausa.
- Menú de pausa con Esc: continuar, guardar estado, cargar estado, reiniciar, volver a la biblioteca.
- Controles: teclado con distribución predeterminada y control de Xbox o genérico detectado solo. Pantalla sencilla para cambiar teclas.
- Ajustes: volumen, tamaño de pantalla, pantalla completa (F11), avance rápido (barra espaciadora).
- Interfaz en español.

## No metas (por ahora)
- Juego en línea o cable link, trucos, otras consolas, Mac o celular.
- Portadas descargadas de internet (posible versión 2; la v1 muestra una tarjeta con el color de cada consola).

## Anti-metas (sería un fracaso aunque funcione)
- Tener que instalar .NET, Python u otra cosa, o editar archivos de configuración.
- Perder partidas guardadas.
- Que se escuche entrecortado o vaya lento en una PC normal.

## Restricciones
- Solo Windows 10/11 de 64 bits.
- Núcleo de emulación: mGBA 0.10.5 (licencia MPL 2.0) como librería estática `libmgba`. Trae BIOS propio, no hace falta el de Nintendo.
- Los juegos los aporta Esteban.
- Claude trabaja en Linux: debe poder compilar para Windows desde ahí y probar lo más posible antes de entregar.

## Enfoques considerados
1. C# .NET 8 + interfaz de escritorio + SDL2 + mGBA (elegido al inicio). Se cambió porque NuGet no es accesible en el entorno de compilación de Claude.
2. Python + PySide6: más fácil de leer, pero el audio cuesta más y el paquete pesa más.
3. Electron con mGBA web: menú bonito rápido, pero ~150 MB y más memoria.
4. **C++17 + SDL3 + Dear ImGui + libmgba** (elegido finalmente). Se compila desde Linux para Windows con MinGW, pesa pocos MB y se prueba en Linux y en Wine.
Descartado: modificar el programa original de mGBA (C++/Qt, código grande).

Esteban pidió "algo simple" y delegó la parte técnica, así que la elección es de Claude.

## Decisiones técnicas (llamadas de Claude)
- Interfaz (biblioteca, pausa, ajustes) con **Dear ImGui**.
- Ventana, audio, teclado y controles con **SDL3**.
- mGBA enlazado directamente: ROM en memoria, .sav con mCoreLoadSaveFile, save states con mCoreSaveStateNamed.
- Ritmo a la frecuencia real de la consola (~59,73 cuadros por segundo) con audio en cola.
- .zip leídos con miniz.
- Datos junto al programa en `Datos/` (juegos copiados, guardados, estados, `biblioteca.json`, `ajustes.json`), para que respaldar sea copiar una carpeta.
- Consola detectada por la cabecera del ROM y título leído de ella.
- Pruebas en Linux con ROMs homebrew de prueba libres, y prueba de humo del .exe en Wine.

## Queda a criterio del constructor
Estructura interna del código, diseño visual exacto de la biblioteca, mapeo de teclas predeterminado.
