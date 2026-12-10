#ifndef RECOVERY_H
#define RECOVERY_H

#include <stdbool.h>
#include "document.h"
#include "history.h"
#include "filestate.h"

// Recuperación automática: mientras el diagrama tenga cambios sin guardar, después de cada
// cambio se escribe una copia en la carpeta "recuperacion" (nunca encima del archivo del
// usuario). Al cerrar bien Entia, o en cuanto el diagrama vuelve a estar guardado, la copia
// se borra. Si Entia se cierra de golpe, la copia se queda y, al volver a abrirlo, se ofrece
// recuperarla.
//
// Cada Entia abierto usa sus propios archivos y mantiene una marca de "en uso": así nunca
// se ofrece recuperar la copia de otro Entia que esté abierto en ese momento.

typedef struct {
    bool  ready;                          // hay carpeta donde escribir
    char  folder[PLATFORM_PATH_MAX - 128];   // ...\recuperacion\ (con separador al final)
    char  backupPath[PLATFORM_PATH_MAX];  // copia de esta sesión
    struct PlatformLock *lock;            // marca de "en uso" de esta sesión
    int   backedState;                    // estado del historial de la última copia (-1: ninguna)
    bool  hasBackup;                      // existe el archivo de copia
} Recovery;

// Prepara la carpeta y la marca de esta sesión. Si no se puede, la recuperación queda
// desactivada (Entia funciona igual, sin copias)
void RecoveryInit(Recovery *r);

// Busca copias de sesiones que terminaron mal y pregunta si se recupera alguna.
// Si se recupera, la carga en 'doc' y deja en 'origin' la ruta del archivo original
// (vacía si nunca se había guardado). Devuelve true si se ha recuperado un diagrama
bool RecoveryOffer(Recovery *r, Document *doc, char *origin, int originSize);

// Llamar en cada fotograma (tras apuntar los cambios en el historial)
void RecoveryUpdate(Recovery *r, const Document *doc, const History *history, const FileState *file);

// Al cerrar Entia bien: se borran la copia y la marca
void RecoveryShutdown(Recovery *r);

#endif
