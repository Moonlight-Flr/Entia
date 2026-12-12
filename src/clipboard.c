// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "clipboard.h"

#define PASTE_OFFSET 20.0f   // desplazamiento de cada pegado respecto a la copia (unidades de la hoja)

void ClipboardInit(Clipboard *cb)
{
    memset(cb, 0, sizeof *cb);
}

void ClipboardFree(Clipboard *cb)
{
    free(cb->shapes);
    free(cb->conns);
    memset(cb, 0, sizeof *cb);
}

bool ClipboardIsEmpty(const Clipboard *cb)
{
    return cb->count == 0;
}

bool ClipboardCopy(Clipboard *cb, const Selection *sel, const Document *doc)
{
    // Cuántos símbolos hay seleccionados (las conexiones solas no se copian)
    int shapes = 0;
    for (int i = 0; i < sel->count; i++)
        if (DocFindById(doc, sel->ids[i]) >= 0) shapes++;
    if (shapes == 0) return false;

    Shape      *newShapes = malloc((size_t)shapes * sizeof *newShapes);
    Connection *newConns  = (doc->connCount > 0) ? malloc((size_t)doc->connCount * sizeof *newConns) : NULL;
    if (newShapes == NULL || (doc->connCount > 0 && newConns == NULL)) {
        free(newShapes);
        free(newConns);
        return false;
    }

    // Símbolos en el orden de dibujo (así lo pegado se superpone igual que el original)
    int count = 0;
    for (int i = 0; i < doc->count; i++)
        if (SelContains(sel, doc->shapes[i].id)) newShapes[count++] = doc->shapes[i];

    // Conexiones cuyos dos extremos se copian (estén o no seleccionadas)
    int connCount = 0;
    for (int i = 0; i < doc->connCount; i++) {
        const Connection *c = &doc->conns[i];
        if (SelContains(sel, c->fromId) && SelContains(sel, c->toId)) newConns[connCount++] = *c;
    }

    ClipboardFree(cb);
    cb->shapes     = newShapes;
    cb->count      = count;
    cb->conns      = newConns;
    cb->connCount  = connCount;
    cb->pasteCount = 0;
    return true;
}

// Identificador nuevo que corresponde a uno de la copia (o -1)
static int MapId(const int *oldIds, const int *newIds, int count, int oldId)
{
    for (int i = 0; i < count; i++)
        if (oldIds[i] == oldId) return newIds[i];
    return -1;
}

// Desplazamiento para pegar: en cascada, pero sin salir de la hoja
static Vector2 PasteOffset(const Clipboard *cb, Vector2 page, float step)
{
    Rectangle u = ShapeVisualBounds(&cb->shapes[0]);
    for (int i = 1; i < cb->count; i++) {
        Rectangle b = ShapeVisualBounds(&cb->shapes[i]);
        float x1 = fmaxf(u.x + u.width, b.x + b.width), y1 = fmaxf(u.y + u.height, b.y + b.height);
        u.x = fminf(u.x, b.x);
        u.y = fminf(u.y, b.y);
        u.width  = x1 - u.x;
        u.height = y1 - u.y;
    }

    Vector2 off = { step, step };
    if (u.x + off.x + u.width  > page.x) off.x = page.x - u.width  - u.x;
    if (u.y + off.y + u.height > page.y) off.y = page.y - u.height - u.y;
    if (u.x + off.x < 0.0f) off.x = -u.x;
    if (u.y + off.y < 0.0f) off.y = -u.y;
    return off;
}

bool ClipboardPaste(Clipboard *cb, Document *doc, Selection *sel)
{
    if (cb->count == 0) return false;

    int *oldIds = malloc((size_t)cb->count * sizeof *oldIds);
    int *newIds = malloc((size_t)cb->count * sizeof *newIds);
    if (oldIds == NULL || newIds == NULL) { free(oldIds); free(newIds); return false; }

    cb->pasteCount++;
    Vector2 off = PasteOffset(cb, PageGetSize(doc->page), PASTE_OFFSET * (float)cb->pasteCount);
    SelClear(sel);

    // Símbolos: copia exacta con identificador nuevo, desplazada
    int pasted = 0;
    for (int i = 0; i < cb->count; i++) {
        const Shape *src = &cb->shapes[i];
        Shape *s = DocAddShape(doc, src->type, (Vector2){ 0, 0 });
        if (s == NULL) break;
        int id = s->id;
        *s = *src;
        s->id = id;
        s->bounds.x += off.x;
        s->bounds.y += off.y;
        oldIds[pasted] = src->id;
        newIds[pasted] = id;
        pasted++;
        SelAdd(sel, id);
    }

    // Conexiones entre los símbolos pegados (dobleces desplazados; los extremos fijados
    // y la etiqueta van en coordenadas relativas, así que no hay que tocarlos)
    for (int i = 0; i < cb->connCount; i++) {
        const Connection *src = &cb->conns[i];
        int from = MapId(oldIds, newIds, pasted, src->fromId);
        int to   = MapId(oldIds, newIds, pasted, src->toId);
        if (from < 0 || to < 0) continue;
        Connection *c = DocAddConnection(doc, from, to, CONN_KIND_LINE);
        if (c == NULL) break;
        int id = c->id;
        *c = *src;
        c->id     = id;
        c->fromId = from;
        c->toId   = to;
        for (int k = 0; k < c->pointCount; k++) {
            c->points[k].x += off.x;
            c->points[k].y += off.y;
        }
        SelAdd(sel, id);
    }

    free(oldIds);
    free(newIds);
    return pasted > 0;
}

bool SelDuplicate(Selection *sel, Document *doc)
{
    Clipboard temp;
    ClipboardInit(&temp);
    bool ok = ClipboardCopy(&temp, sel, doc) && ClipboardPaste(&temp, doc, sel);
    ClipboardFree(&temp);
    return ok;
}
