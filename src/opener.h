// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef OPENER_H
#define OPENER_H

#include "doctabs.h"
#include "recovery.h"
#include "platform.h"

// Abrir diagramas por su ruta: desde la ventana Abrir, Recientes, soltándolos sobre la ventana
// o sobre el .exe, o los que manda otra copia de Entia. Se apuntan en una cola y se abren todos
// juntos, cada uno en su pestaña (si ya está abierto, solo se va a la suya)

#define OPEN_QUEUE_MAX 16

typedef struct {
    char paths[OPEN_QUEUE_MAX][PLATFORM_PATH_MAX];
    int  count;
} OpenQueue;

void OpenQueueAdd(OpenQueue *q, const char *path);

// Apunta los archivos soltados sobre la ventana y los que han llegado de otra copia de Entia
void OpenQueueCollect(OpenQueue *q);

// Abre todo lo apuntado y vacía la cola. Antes de cada uno llama a 'leaveTab' (para terminar lo
// que esté a medias en la pestaña activa). Avisa de lo que no se pudo abrir, y lo que se abre
// pasa a la lista de recientes
void OpenQueueProcess(OpenQueue *q, DocTabs *tabs, Recovery *recovery,
                      void (*leaveTab)(void *user), void *user);

#endif
