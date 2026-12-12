// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef HISTORY_H
#define HISTORY_H

#include <stdbool.h>
#include "document.h"

// Deshacer y rehacer.
//
// Funciona con "fotos" del documento: se guarda una copia del diagrama cada vez que
// termina un cambio (al soltar el ratón tras mover o redimensionar, al terminar de
// escribir...). Deshacer vuelve a la foto anterior; rehacer, a la siguiente.
// Así no hace falta que cada parte de la app avise de lo que cambia.

#define HISTORY_LIMIT 200   // pasos que se pueden deshacer como máximo

typedef struct {
    Shape      *shapes;
    int         count;
    Connection *conns;
    int         connCount;
    int         nextId;
    PageSize    page;
    int         stateId;     // número de este estado (sirve para saber si coincide con el guardado)
} DocSnapshot;

typedef struct {
    DocSnapshot *items;
    int          count;
    int          capacity;
} SnapshotStack;

typedef struct {
    SnapshotStack undo;      // estados anteriores
    SnapshotStack redo;      // estados deshechos (para rehacer)
    DocSnapshot   current;   // último estado guardado del documento
    int           lastStateId;
} History;

void HistoryInit(History *h, const Document *doc);
void HistoryFree(History *h);

// Si el documento ha cambiado desde la última foto, guarda la anterior para poder deshacer.
// Llamar en cada fotograma cuando no haya ninguna acción a medias (ratón suelto, sin escribir)
void HistoryTrack(History *h, const Document *doc);

// Deshacer / rehacer. Devuelven false si no hay nada que deshacer o rehacer
bool HistoryUndo(History *h, Document *doc);
bool HistoryRedo(History *h, Document *doc);

bool HistoryCanUndo(const History *h);
bool HistoryCanRedo(const History *h);

// Número del estado actual del documento. Cambia con cada cambio y vuelve al mismo valor al
// deshacer o rehacer hasta ese estado: si coincide con el de cuando se guardó, no hay cambios
int  HistoryStateId(const History *h);

#endif
