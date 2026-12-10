#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include <stdio.h>

// Funciones que dependen del sistema operativo: las ventanas estándar para elegir archivo,
// los avisos y abrir archivos cuya ruta tiene tildes o eñes.
// Todas las rutas van en UTF-8 (como el resto de textos de Entia).
//
// En Windows se usan las ventanas normales de Windows. En Linux, las de zenity.
// (Este módulo no incluye raylib.h: windows.h y raylib.h no pueden ir juntos)

#define PLATFORM_PATH_MAX 1024

typedef enum {
    ASK_SAVE,      // guardar los cambios
    ASK_DISCARD,   // no guardar
    ASK_CANCEL     // no hacer nada (seguir con el diagrama)
} AskResult;

// Ventana "Guardar como" para un tipo de archivo: 'ext' sin punto ("entia", "png", "pdf") y
// 'description' para el filtro ("Diagramas de Entia"). 'suggested' es la ruta o el nombre
// propuesto (puede ser NULL). Devuelve false si el usuario cancela.
// La ruta siempre termina en ".ext"
bool      PlatformSaveDialog(const char *title, const char *ext, const char *description,
                             const char *suggested, char *out, int outSize);

// Ventana "Abrir". Devuelve false si el usuario cancela
bool      PlatformOpenDialog(char *out, int outSize);

// "¿Guardar los cambios de «nombre»?"  Guardar / No guardar / Cancelar
AskResult PlatformAskSaveChanges(const char *docName);

// Aviso de error con un botón Aceptar
void      PlatformShowError(const char *message);

// Como fopen, pero la ruta va en UTF-8 (en Windows, fopen no admite tildes en la ruta)
FILE     *PlatformFopen(const char *path, const char *mode);

#endif
