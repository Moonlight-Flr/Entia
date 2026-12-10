#include <stdlib.h>
#include "selection.h"

#define SEL_INITIAL_CAPACITY 16

void SelInit(Selection *sel)
{
    sel->ids      = NULL;
    sel->count    = 0;
    sel->capacity = 0;
}

void SelFree(Selection *sel)
{
    free(sel->ids);
    SelInit(sel);
}

void SelClear(Selection *sel)
{
    sel->count = 0;
}

bool SelContains(const Selection *sel, int id)
{
    for (int i = 0; i < sel->count; i++)
        if (sel->ids[i] == id) return true;
    return false;
}

void SelAdd(Selection *sel, int id)
{
    if (SelContains(sel, id)) return;

    if (sel->count == sel->capacity) {
        int  newCapacity = (sel->capacity == 0) ? SEL_INITIAL_CAPACITY : sel->capacity * 2;
        int *grown = realloc(sel->ids, (size_t)newCapacity * sizeof *grown);
        if (grown == NULL) return;
        sel->ids      = grown;
        sel->capacity = newCapacity;
    }
    sel->ids[sel->count++] = id;
}

void SelRemove(Selection *sel, int id)
{
    for (int i = 0; i < sel->count; i++) {
        if (sel->ids[i] == id) {
            sel->ids[i] = sel->ids[--sel->count];   // el orden no importa
            return;
        }
    }
}

void SelToggle(Selection *sel, int id)
{
    if (SelContains(sel, id)) SelRemove(sel, id);
    else                      SelAdd(sel, id);
}

void SelSetSingle(Selection *sel, int id)
{
    SelClear(sel);
    SelAdd(sel, id);
}

void SelSelectAll(Selection *sel, const Document *doc)
{
    SelClear(sel);
    for (int i = 0; i < doc->count; i++)     SelAdd(sel, doc->shapes[i].id);
    for (int i = 0; i < doc->connCount; i++) SelAdd(sel, doc->conns[i].id);
}

void SelPrune(Selection *sel, const Document *doc)
{
    for (int i = sel->count - 1; i >= 0; i--) {
        int id = sel->ids[i];
        if (DocFindById(doc, id) < 0 && DocFindConnectionById(doc, id) < 0)
            sel->ids[i] = sel->ids[--sel->count];
    }
}

bool SelBounds(const Selection *sel, const Document *doc, Rectangle *out)
{
    bool  found = false;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index < 0) continue;

        Rectangle b = ShapeVisualBounds(&doc->shapes[index]);
        if (!found) {
            x0 = b.x; y0 = b.y; x1 = b.x + b.width; y1 = b.y + b.height;
            found = true;
        } else {
            if (b.x < x0)              x0 = b.x;
            if (b.y < y0)              y0 = b.y;
            if (b.x + b.width  > x1)   x1 = b.x + b.width;
            if (b.y + b.height > y1)   y1 = b.y + b.height;
        }
    }

    if (found) *out = (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
    return found;
}

void SelMove(const Selection *sel, Document *doc, Vector2 delta)
{
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index < 0) continue;
        doc->shapes[index].bounds.x += delta.x;
        doc->shapes[index].bounds.y += delta.y;
    }

    for (int i = 0; i < doc->connCount; i++) {
        Connection *c = &doc->conns[i];
        if (!SelContains(sel, c->fromId) || !SelContains(sel, c->toId)) continue;
        for (int k = 0; k < c->pointCount; k++) {
            c->points[k].x += delta.x;
            c->points[k].y += delta.y;
        }
    }
}

bool SelToggleOrthogonal(const Selection *sel, Document *doc)
{
    // Si alguna no es ortogonal, todas pasan a serlo; si todas lo son, dejan de serlo
    bool any = false, allOrthogonal = true;
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindConnectionById(doc, sel->ids[i]);
        if (index < 0) continue;
        any = true;
        if (!doc->conns[index].orthogonal) allOrthogonal = false;
    }
    if (!any) return false;

    for (int i = 0; i < sel->count; i++) {
        int index = DocFindConnectionById(doc, sel->ids[i]);
        if (index >= 0) doc->conns[index].orthogonal = !allOrthogonal;
    }
    return true;
}

void SelDelete(Selection *sel, Document *doc)
{
    for (int i = 0; i < sel->count; i++) {
        int id = sel->ids[i];
        DocRemoveShapeAt(doc, DocFindById(doc, id));                  // si es un símbolo
        DocRemoveConnectionAt(doc, DocFindConnectionById(doc, id));   // si es una conexión
    }
    SelClear(sel);
}
