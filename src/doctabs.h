// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef DOCTABS_H
#define DOCTABS_H

#include <stdbool.h>
#include "raylib.h"
#include "document.h"
#include "history.h"
#include "filestate.h"
#include "selection.h"
#include "canvas.h"
#include "recovery.h"

#define DOC_TABS_MAX 8   // pestañas abiertas a la vez como mucho

// Todo lo de un diagrama abierto: cada pestaña tiene lo suyo (el portapapeles es común)
typedef struct {
    Document     doc;
    History      history;     // deshacer y rehacer
    FileState    file;        // dónde está guardado y si tiene cambios
    Selection    selection;
    CanvasView   view;        // zoom y posición
    PageSize     shownPage;   // hoja con la que se ajustó la vista (si cambia, se reajusta)
    bool         needsFit;    // ajustar la hoja a la ventana la próxima vez que se vea
    RecoveryCopy recovery;    // su copia de recuperación
    int          untitled;    // número para distinguir las "Sin título" (1 = sin número)
} DocTab;

typedef struct {
    DocTab *items[DOC_TABS_MAX];   // en el orden en que se ven
    int     count;
    int     active;                // la que se ve
} DocTabs;

// Empieza con una pestaña "Sin título" vacía
void    DocTabsInit(DocTabs *t, Recovery *recovery);
void    DocTabsFree(DocTabs *t);              // (las copias de recuperación se borran)

DocTab *DocTabsActive(DocTabs *t);
bool    DocTabsFull(const DocTabs *t);

// Añade una pestaña "Sin título" vacía detrás de la activa y la activa.
// Devuelve NULL si ya hay DOC_TABS_MAX
DocTab *DocTabsAdd(DocTabs *t, Recovery *recovery);

// Cierra la pestaña 'index' (sin preguntar: eso lo hace quien llama). Si era la última,
// queda una "Sin título" vacía
void    DocTabsClose(DocTabs *t, int index, Recovery *recovery);

void    DocTabsActivate(DocTabs *t, int index);

// Cambia una pestaña de sitio (arrastrándola). La activa sigue siendo la misma
void    DocTabsMove(DocTabs *t, int from, int to);

// Pestaña con ese archivo abierto, o -1
int     DocTabsFindPath(const DocTabs *t, const char *path);

// Nombre para mostrar: el del archivo, o "Sin título" ("Sin título 2", 3... si hay varias)
void    DocTabName(const DocTab *tab, char *out, size_t size);

// ¿Es una "Sin título" sin tocar? (al abrir un archivo se aprovecha en vez de abrir otra)
bool    DocTabIsPristine(const DocTab *tab);

// Tras cargar un diagrama en la pestaña: historial nuevo, nada seleccionado, hoja ajustada
void    DocTabRestart(DocTab *tab);

#endif
