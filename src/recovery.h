// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef RECOVERY_H
#define RECOVERY_H

#include <stdbool.h>
#include "document.h"
#include "history.h"
#include "filestate.h"

// Recuperación automática: mientras un diagrama tenga cambios sin guardar, después de cada
// cambio se escribe una copia en la carpeta "recuperacion" (nunca encima del archivo del
// usuario). Al cerrar bien su pestaña o Entia, o en cuanto el diagrama vuelve a estar
// guardado, la copia se borra. Si Entia se cierra de golpe, las copias se quedan y, al volver
// a abrirlo, se ofrece recuperarlas (cada una en su pestaña).
//
// Cada Entia abierto usa sus propios archivos y mantiene una marca de "en uso": así nunca
// se ofrece recuperar la copia de otro Entia que esté abierto en ese momento.
//
// Nombres:  copia-<proceso>-<hora>-<n>.entia  (copia de la pestaña n)
//           copia-<proceso>-<hora>.enuso      (marca de "en uso" de la sesión)

// La sesión (una por Entia abierto)
typedef struct {
    bool  ready;                              // hay carpeta donde escribir
    char  folder[PLATFORM_PATH_MAX - 128];    // ...\recuperacion\ (con separador al final)
    char  base[PLATFORM_PATH_MAX];            // ...\recuperacion\copia-<proceso>-<hora>
    struct PlatformLock *lock;                // marca de "en uso" de esta sesión
    int   nextCopy;                           // número para la siguiente pestaña
} Recovery;

// La copia de un diagrama (una por pestaña)
typedef struct {
    char  path[PLATFORM_PATH_MAX];
    int   backedState;   // estado del historial de la última copia (-1: ninguna)
    bool  hasBackup;     // existe el archivo de copia
} RecoveryCopy;

// Prepara la carpeta y la marca de esta sesión. Si no se puede, la recuperación queda
// desactivada (Entia funciona igual, sin copias)
void RecoveryInit(Recovery *r);

// Para cada pestaña nueva: le da un nombre de copia propio (aún no escribe nada)
void RecoveryCopyInit(Recovery *r, RecoveryCopy *copy);

// Busca copias de sesiones que terminaron mal y pregunta, una a una, si se recuperan.
// Por cada una que se acepta llama a 'open' con la copia y la ruta del archivo original
// (vacía si nunca se había guardado); 'open' devuelve false si no la pudo abrir (por ejemplo,
// porque ya no caben más pestañas: entonces la copia se conserva para otra vez).
// Devuelve cuántas se han recuperado
int  RecoveryOffer(Recovery *r, bool (*open)(const char *copyPath, const char *origin, void *user), void *user);

// Llamar en cada fotograma para cada pestaña (tras apuntar los cambios en su historial)
void RecoveryUpdate(Recovery *r, RecoveryCopy *copy, const Document *doc, const History *history,
                    const FileState *file);

// Al cerrar una pestaña (o Entia) bien: se borra su copia
void RecoveryCopyRemove(RecoveryCopy *copy);

// Al cerrar Entia bien: se suelta (y borra) la marca de la sesión
void RecoveryShutdown(Recovery *r);

#endif
