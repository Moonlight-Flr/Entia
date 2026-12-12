// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "doctabs.h"

static DocTab *NewTab(Recovery *recovery)
{
    DocTab *tab = calloc(1, sizeof *tab);
    if (tab == NULL) return NULL;
    DocInit(&tab->doc, PAGE_A4);
    HistoryInit(&tab->history, &tab->doc);
    FileStateReset(&tab->file, &tab->history);
    SelInit(&tab->selection);
    tab->shownPage = tab->doc.page;
    tab->needsFit  = true;
    RecoveryCopyInit(recovery, &tab->recovery);
    return tab;
}

static void FreeTab(DocTab *tab)
{
    RecoveryCopyRemove(&tab->recovery);
    SelFree(&tab->selection);
    HistoryFree(&tab->history);
    DocFree(&tab->doc);
    free(tab);
}

void DocTabsInit(DocTabs *t, Recovery *recovery)
{
    memset(t, 0, sizeof *t);
    t->items[0] = NewTab(recovery);
    t->count    = (t->items[0] != NULL) ? 1 : 0;
    if (t->count == 0) abort();   // sin memoria ni para un diagrama vacío: no se puede seguir
    t->items[0]->untitled = 1;
}

void DocTabsFree(DocTabs *t)
{
    for (int i = 0; i < t->count; i++) FreeTab(t->items[i]);
    t->count  = 0;
    t->active = 0;
}

DocTab *DocTabsActive(DocTabs *t) { return t->items[t->active]; }
bool    DocTabsFull(const DocTabs *t) { return t->count >= DOC_TABS_MAX; }

// El número más bajo que no use otra "Sin título" abierta
static int FreeUntitledNumber(const DocTabs *t)
{
    for (int n = 1;; n++) {
        bool used = false;
        for (int i = 0; i < t->count; i++)
            if (t->items[i]->file.path[0] == '\0' && t->items[i]->untitled == n) used = true;
        if (!used) return n;
    }
}

void DocTabName(const DocTab *tab, char *out, size_t size)
{
    if (tab->file.path[0] == '\0' && tab->untitled > 1) snprintf(out, size, "Sin título %d", tab->untitled);
    else                                                FileStateName(&tab->file, out, size);
}

DocTab *DocTabsAdd(DocTabs *t, Recovery *recovery)
{
    if (DocTabsFull(t)) return NULL;
    DocTab *tab = NewTab(recovery);
    if (tab == NULL) return NULL;
    tab->untitled = FreeUntitledNumber(t);
    int at = t->active + 1;   // detrás de la activa
    memmove(&t->items[at + 1], &t->items[at], (size_t)(t->count - at) * sizeof t->items[0]);
    t->items[at] = tab;
    t->count++;
    t->active = at;
    return tab;
}

void DocTabsClose(DocTabs *t, int index, Recovery *recovery)
{
    if (index < 0 || index >= t->count) return;
    FreeTab(t->items[index]);
    memmove(&t->items[index], &t->items[index + 1], (size_t)(t->count - index - 1) * sizeof t->items[0]);
    t->count--;

    if (t->count == 0) {   // la última: queda una vacía (Entia no se cierra)
        t->items[0] = NewTab(recovery);
        t->count    = (t->items[0] != NULL) ? 1 : 0;
        if (t->count == 0) abort();
        t->items[0]->untitled = 1;
        t->active = 0;
        return;
    }
    // Como en los navegadores: si se cierra la activa, pasa a la de su derecha (o la anterior)
    if (index < t->active || t->active >= t->count) t->active--;
    if (t->active < 0) t->active = 0;
}

void DocTabsActivate(DocTabs *t, int index)
{
    if (index >= 0 && index < t->count) t->active = index;
}

int DocTabsFindPath(const DocTabs *t, const char *path)
{
    for (int i = 0; i < t->count; i++)
        if (t->items[i]->file.path[0] != '\0' && PlatformSamePath(t->items[i]->file.path, path)) return i;
    return -1;
}

bool DocTabIsPristine(const DocTab *tab)
{
    return tab->file.path[0] == '\0' && !FileStateIsDirty(&tab->file, &tab->history) &&
           tab->doc.count == 0 && tab->doc.connCount == 0 &&
           !HistoryCanUndo(&tab->history) && !HistoryCanRedo(&tab->history);
}

void DocTabRestart(DocTab *tab)
{
    HistoryFree(&tab->history);
    HistoryInit(&tab->history, &tab->doc);
    SelClear(&tab->selection);
    tab->shownPage = tab->doc.page;
    tab->needsFit  = true;
}

void DocTabsMove(DocTabs *t, int from, int to)
{
    if (from < 0 || from >= t->count || to < 0 || to >= t->count || from == to) return;
    DocTab *active = t->items[t->active];
    DocTab *moving = t->items[from];
    if (from < to) memmove(&t->items[from], &t->items[from + 1], (size_t)(to - from) * sizeof t->items[0]);
    else           memmove(&t->items[to + 1], &t->items[to], (size_t)(from - to) * sizeof t->items[0]);
    t->items[to] = moving;
    for (int i = 0; i < t->count; i++) if (t->items[i] == active) t->active = i;
}
