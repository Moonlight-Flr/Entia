# Entia — editor de diagramas entidad-relación
# © 2026 Moonlight

cmake_minimum_required(VERSION 3.20)
project(Entia C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Módulos propios de CMake (carpeta cmake/)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(EmbedFiles)

# --- raylib: se descarga y compila automáticamente dentro del proyecto ---
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.10 CACHE STRING "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# --- Fuentes tipográficas: se incrustan dentro del .exe ---
set(FONT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")

file(GLOB INTER_FONT "${FONT_DIR}/Inter*Regular.ttf")   # acepta Inter-Regular o Inter_18pt-Regular
if(NOT INTER_FONT)
    message(FATAL_ERROR "No se encuentra la fuente Inter (Inter*Regular.ttf) en assets/fonts/")
endif()
list(SORT INTER_FONT)
list(GET INTER_FONT 0 INTER_FONT)

foreach(font Arimo-Regular.ttf Arimo-Bold.ttf)
    if(NOT EXISTS "${FONT_DIR}/${font}")
        message(FATAL_ERROR "No se encuentra la fuente ${font} en assets/fonts/")
    endif()
endforeach()

set(EMBEDDED_FONTS_C "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_fonts.c")
embed_files(OUTPUT "${EMBEDDED_FONTS_C}"
    FILES "${INTER_FONT}"                 font_inter_regular
          "${FONT_DIR}/Arimo-Regular.ttf" font_arimo_regular
          "${FONT_DIR}/Arimo-Bold.ttf"    font_arimo_bold)

# --- Nuestra aplicación: todos los .c dentro de src/ + las fuentes incrustadas ---
file(GLOB_RECURSE ENTIA_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)
add_executable(Entia ${ENTIA_SOURCES} "${EMBEDDED_FONTS_C}")
target_link_libraries(Entia PRIVATE raylib)

# En Linux, las funciones matemáticas (sqrtf, cosf...) están en una biblioteca aparte
if(UNIX)
    target_link_libraries(Entia PRIVATE m)
endif()

# Avisos del compilador: ayudan a detectar errores pronto
target_compile_options(Entia PRIVATE -Wall -Wextra)

# En Windows: las ventanas estándar de Guardar y Abrir (comdlg32), leer los archivos que se
# pasan al programa (shell32) y el icono (se llama GLFW_ICON para que la ventana lo use también)
if(WIN32)
    enable_language(RC)
    target_sources(Entia PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/entia.rc")
    target_link_libraries(Entia PRIVATE comdlg32 shell32)
endif()

# En Windows: enlazado estático -> un solo .exe sin DLLs extra
if(MINGW)
    target_link_options(Entia PRIVATE -static)
endif()
