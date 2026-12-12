// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef RECENT_H
#define RECENT_H

#include <stdbool.h>

// Diagramas abiertos o guardados hace poco (el último, el primero). Se guardan en
// "recientes.txt", en la carpeta de datos de Entia (una ruta por línea, en UTF-8)

#define RECENT_MAX 10

void        RecentLoad(void);
int         RecentCount(void);
const char *RecentGet(int index);         // 0 = el más reciente
void        RecentAdd(const char *path);  // lo pone el primero (y guarda la lista)
void        RecentRemove(const char *path);
void        RecentClear(void);

#endif
