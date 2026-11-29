cmake_minimum_required(VERSION 3.20)
project(Emulador C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(PRUEBAS "Compilar pruebas" ON)
set(TP ${CMAKE_SOURCE_DIR}/third_party)

if(ANDROID)
  # En Android, SDL se compila aquí mismo como librería compartida (libSDL3.so) y Big Nemu es libmain.so
  set(SDL_SHARED ON CACHE BOOL "" FORCE)
  set(SDL_STATIC OFF CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  add_subdirectory(${TP}/SDL3-src ${CMAKE_BINARY_DIR}/SDL3 EXCLUDE_FROM_ALL)
  set(PRUEBAS OFF)
else()
  find_package(SDL3 REQUIRED CONFIG)
endif()

add_library(terceros STATIC ${TP}/miniz/miniz.c)
target_compile_definitions(terceros PUBLIC MINIZ_NO_ZLIB_COMPATIBLE_NAMES)
target_include_directories(terceros PUBLIC ${TP}/miniz ${TP} ${TP}/stb ${TP}/dr_libs)

file(GLOB_RECURSE NUCLEO_SRC CONFIGURE_DEPENDS src/core/*.cpp src/library/*.cpp src/emu/*.cpp src/settings/*.cpp src/input/*.cpp src/audio/*.cpp)
add_library(emucore STATIC ${NUCLEO_SRC} src/version.h)
set_target_properties(emucore PROPERTIES LINKER_LANGUAGE CXX)
target_include_directories(emucore PUBLIC src)
target_link_libraries(emucore PUBLIC terceros SDL3::SDL3)
if(NOT WIN32 AND NOT ANDROID)
  target_link_libraries(emucore PUBLIC m pthread)
endif()

add_library(imgui STATIC ${TP}/imgui/imgui.cpp ${TP}/imgui/imgui_draw.cpp ${TP}/imgui/imgui_tables.cpp
  ${TP}/imgui/imgui_widgets.cpp ${TP}/imgui/backends/imgui_impl_sdl3.cpp ${TP}/imgui/backends/imgui_impl_sdlrenderer3.cpp)
target_include_directories(imgui PUBLIC ${TP}/imgui ${TP}/imgui/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3)

file(GLOB_RECURSE UI_SRC CONFIGURE_DEPENDS src/ui/*.cpp src/app/*.cpp)
set(RECURSOS "")
if(WIN32 AND EXISTS ${CMAKE_SOURCE_DIR}/src/app/emulador.rc)
  set(RECURSOS src/app/emulador.rc)
  # el ícono va dentro del .exe: si cambia icono.ico hay que volver a compilar el recurso
  set_source_files_properties(src/app/emulador.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/src/app/icono.ico)
endif()
if(ANDROID)
  add_library(Emulador SHARED src/main.cpp ${UI_SRC})
  set_target_properties(Emulador PROPERTIES OUTPUT_NAME "main")
  target_link_libraries(Emulador PRIVATE android log)
else()
  add_executable(Emulador src/main.cpp ${UI_SRC} ${RECURSOS})
endif()
target_link_libraries(Emulador PRIVATE emucore imgui)
if(APPLE)
  set(ICONO_MAC ${CMAKE_SOURCE_DIR}/src/app/icono.icns)
  set_source_files_properties(${ICONO_MAC} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  target_sources(Emulador PRIVATE ${ICONO_MAC})
  set_target_properties(Emulador PROPERTIES
    MACOSX_BUNDLE ON
    OUTPUT_NAME "Big Nemu"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/cmake/macos/Info.plist.in)
  # El arte va dentro de la app, en Contents/Resources/Tema
  add_custom_command(TARGET Emulador POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/dist/Tema
            "$<TARGET_BUNDLE_CONTENT_DIR:Emulador>/Resources/Tema"
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/dist/Incluidos
            "$<TARGET_BUNDLE_CONTENT_DIR:Emulador>/Resources/Incluidos"
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_BINARY_DIR}/Nucleos
            "$<TARGET_BUNDLE_CONTENT_DIR:Emulador>/Resources/Nucleos")
endif()
if(WIN32)
  set_target_properties(Emulador PROPERTIES WIN32_EXECUTABLE ON OUTPUT_NAME "BigNemu")
  target_link_options(Emulador PRIVATE -static -static-libgcc -static-libstdc++)
endif()

if(PRUEBAS)
  file(GLOB PRUEBAS_SRC CONFIGURE_DEPENDS tests/*.cpp)
  add_executable(pruebas ${PRUEBAS_SRC} ${UI_PRUEBAS})
  target_link_libraries(pruebas PRIVATE emucore)
  target_compile_definitions(pruebas PRIVATE PRUEBAS_ROMS="${TP}/roms" PRUEBAS_NUCLEOS="${CMAKE_BINARY_DIR}/Nucleos")
endif()
