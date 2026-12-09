cmake_minimum_required(VERSION 3.20)
project(Entia C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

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

# --- Nuestra aplicación: todos los .c dentro de src/ ---
file(GLOB_RECURSE ENTIA_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)
add_executable(Entia ${ENTIA_SOURCES})
target_link_libraries(Entia PRIVATE raylib)

# Avisos del compilador: ayudan a detectar errores pronto
target_compile_options(Entia PRIVATE -Wall -Wextra)

# En Windows: enlazado estático -> un solo .exe sin DLLs extra
if(MINGW)
    target_link_options(Entia PRIVATE -static)
endif()