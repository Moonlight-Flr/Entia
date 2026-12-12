// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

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

// Pregunta de sí o no (devuelve true si se elige Sí)
bool      PlatformAskYesNo(const char *message);

// ---------- Archivos y carpetas (rutas en UTF-8) ----------

// Carpeta para los datos de Entia (copias de recuperación, configuración...): junto al
// programa si se puede escribir ahí (Entia es portable); si no, la carpeta de datos del
// usuario. Termina en separador ('\' o '/')
bool      PlatformDataDirectory(char *out, int outSize);

bool      PlatformMakeDirectory(const char *path);   // true también si ya existía
bool      PlatformDeleteFile(const char *path);

// Sustituye 'destination' por 'source' de una vez (para guardar sin riesgo de dejar el
// archivo a medias si el ordenador se apaga mientras se escribe)
bool      PlatformReplaceFile(const char *source, const char *destination);

// Archivos de una carpeta que terminan en 'suffix'. Llama a 'visit' con el nombre (sin carpeta)
void      PlatformListFiles(const char *directory, const char *suffix,
                            void (*visit)(const char *name, void *user), void *user);

// Número de este proceso (para que dos Entia abiertos no usen los mismos archivos)
unsigned  PlatformProcessId(void);

// ¿Son el mismo archivo? (en Windows no distingue mayúsculas ni / y \)
bool      PlatformSamePath(const char *a, const char *b);

// Carpeta donde está el programa (con separador al final)
bool      PlatformExeDirectory(char *out, int outSize);

// Llama a 'visit' con el nombre de cada subcarpeta de 'directory' (sin "." ni "..")
void      PlatformListFolders(const char *directory, void (*visit)(const char *name, void *user), void *user);

// Copia una imagen (RGB de 8 bits, de arriba abajo) al portapapeles del sistema. ppm: píxeles
// por metro (para que, al pegarla, salga a su tamaño). window: la ventana de Entia
bool      PlatformCopyImage(const unsigned char *rgb, int width, int height, int ppm, void *window);

// ¿Existe ese archivo?
bool      PlatformFileExists(const char *path);

// ---------- Archivos al arrancar y una sola copia de Entia ----------
// Archivos que se pasan al programa (arrastrar un .entia al .exe, "Abrir con", doble clic si
// está asociado). PlatformSetArgs guarda argc/argv al empezar (en Windows se leen de nuevo en
// UTF-8, para las tildes). Las opciones que empiezan por "--" no cuentan
void      PlatformSetArgs(int argc, char **argv);
int       PlatformGetArgs(char (*out)[PLATFORM_PATH_MAX], int max);

// Si ya hay un Entia abierto, le pasa estas rutas (las abre en pestañas), lo trae al frente y
// devuelve true: entonces esta copia debe terminar sin abrir ventana. Si es el primero, false
bool      PlatformInstanceForward(char (*paths)[PLATFORM_PATH_MAX], int count);

// El primero se queda escuchando (tras crear su ventana) y recoge las rutas que le lleguen
void      PlatformInstanceListen(void *window);
bool      PlatformInstanceTake(char *out, int outSize);   // la siguiente (false si no hay)
void      PlatformInstanceStop(void);

// ---------- Bibliotecas (extensiones) ----------
// Carga una biblioteca (.dll / .so). NULL si no se puede; entonces 'error' dice por qué
void     *PlatformLibraryOpen(const char *path, char *error, int errorSize);
void     *PlatformLibrarySymbol(void *library, const char *name);
void      PlatformLibraryClose(void *library);

// ---------- Procesos ----------
// Otra copia de Entia lanzada por esta (por ejemplo, la ventana de atajos)
typedef struct {
    bool  active;
    void *handle;   // Windows: el proceso
    long  pid;      // Linux: su número
} PlatformProcess;

// Lanza este mismo programa con dos argumentos ("--atajos 1234")
bool      PlatformSpawnSelf(const char *arg1, const char *arg2, PlatformProcess *out);

// ¿Sigue funcionando? (si ya terminó, libera lo que haga falta y deja active = false)
bool      PlatformProcessRunning(PlatformProcess *p);

// Lo cierra (si sigue funcionando)
void      PlatformProcessKill(PlatformProcess *p);

// ¿Existe el proceso con ese número? (para que la ventana de atajos se cierre si Entia ya no está)
bool      PlatformProcessAlive(unsigned pid);

// ---------- Marca de "en uso" ----------
// Un archivo que se mantiene abierto mientras Entia funciona. Si Entia se cierra de golpe,
// el sistema lo libera solo: así se sabe qué copias de recuperación son de una sesión que
// terminó mal (y no de otro Entia abierto ahora mismo)
typedef struct PlatformLock PlatformLock;

PlatformLock *PlatformLockAcquire(const char *path);
void          PlatformLockRelease(PlatformLock *lock);   // también borra el archivo
bool          PlatformLockIsHeld(const char *path);      // ¿lo tiene abierto algún Entia?

#endif
