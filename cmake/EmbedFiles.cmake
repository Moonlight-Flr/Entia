# Entia — editor de diagramas entidad-relación
# © 2026 Moonlight
# SPDX-License-Identifier: MIT

# embed_files(OUTPUT <archivo .c> FILES <ruta> <símbolo> [<ruta> <símbolo> ...])
#
# Convierte archivos binarios (fuentes, iconos...) en arrays de C para incrustarlos
# dentro del ejecutable. Por cada archivo genera:
#     const unsigned char <símbolo>[];
#     const unsigned int  <símbolo>_size;
function(embed_files)
    cmake_parse_arguments(EF "" "OUTPUT" "FILES" ${ARGN})

    set(content "// Archivo generado automaticamente por CMake (cmake/EmbedFiles.cmake). No editar.\n\n")

    list(LENGTH EF_FILES count)
    math(EXPR last "${count} - 1")
    foreach(i RANGE 0 ${last} 2)
        math(EXPR j "${i} + 1")
        list(GET EF_FILES ${i} path)
        list(GET EF_FILES ${j} symbol)

        file(READ "${path}" hex HEX)
        string(LENGTH "${hex}" hexLength)
        math(EXPR size "${hexLength} / 2")
        string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")

        string(APPEND content "const unsigned char ${symbol}[] = {${bytes}};\n")
        string(APPEND content "const unsigned int ${symbol}_size = ${size}u;\n\n")

        # Si el archivo original cambia, CMake vuelve a generar el .c
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    endforeach()

    # Solo se reescribe si el contenido cambia (evita recompilar en cada configuración)
    file(WRITE "${EF_OUTPUT}.tmp" "${content}")
    configure_file("${EF_OUTPUT}.tmp" "${EF_OUTPUT}" COPYONLY)
endfunction()
