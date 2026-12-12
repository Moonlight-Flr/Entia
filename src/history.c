// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdlib.h>
#include <string.h>
#include "history.h"

// ---------- Fotos del documento ----------

static void SnapshotFree(DocSnapshot *snap)
{
    free(snap->shapes);
    free(snap->conns);
    snap->shapes    = NULL;
    snap->count     = 0;
    snap->conns     = NULL;
    snap->connCount = 0;
}

static bool SnapshotTake(DocSnapshot *snap, const Document *doc)
{
    Shape      *shapes = NULL;
    Connection *conns  = NULL;

    if (doc->count > 0) {
        shapes = malloc((size_t)doc->count * sizeof *shapes);
        if (shapes == NULL) return false;
        memcpy(shapes, doc->shapes, (size_t)doc->count * sizeof *shapes);
    }
    if (doc->connCount > 0) {
        conns = malloc((size_t)doc->connCount * sizeof *conns);
        if (conns == NULL) { free(shapes); return false; }
        memcpy(conns, doc->conns, (size_t)doc->connCount * sizeof *conns);
    }

    snap->shapes    = shapes;
    snap->count     = doc->count;
    snap->conns     = conns;
    snap->connCount = doc->connCount;
    snap->nextId    = doc->nextId;
    snap->page      = doc->page;
    snap->stateId   = 0;   // lo pone quien guarda la foto en el historial
    return true;
}

static bool SnapshotApply(const DocSnapshot *snap, Document *doc)
{
    if (!DocSetShapes(doc, snap->shapes, snap->count)) return false;
    if (!DocSetConnections(doc, snap->conns, snap->connCount)) return false;
    doc->nextId = snap->nextId;
    doc->page   = snap->page;
    return true;
}

// Compara campo a campo (el texto, solo hasta su final)
static bool ShapesEqual(const Shape *a, const Shape *b)
{
    return a->id == b->id && a->type == b->type &&
           a->bounds.x == b->bounds.x && a->bounds.y == b->bounds.y &&
           a->bounds.width == b->bounds.width && a->bounds.height == b->bounds.height &&
           a->rotation == b->rotation && a->fontSize == b->fontSize &&
           a->underline == b->underline && strcmp(a->text, b->text) == 0;
}

static bool ConnectionsEqual(const Connection *a, const Connection *b)
{
    if (a->id != b->id || a->fromId != b->fromId || a->toId != b->toId ||
        a->doubleLine != b->doubleLine || a->arrow != b->arrow || a->orthogonal != b->orthogonal ||
        a->pointCount != b->pointCount || strcmp(a->label, b->label) != 0 ||
        a->fromAnchored != b->fromAnchored || a->toAnchored != b->toAnchored ||
        a->labelPlaced != b->labelPlaced || a->labelSize != b->labelSize)
        return false;
    if (a->labelPlaced && (a->labelT != b->labelT ||
                           a->labelOffset.x != b->labelOffset.x || a->labelOffset.y != b->labelOffset.y))
        return false;
    if (a->fromAnchored && (a->fromAnchor.x != b->fromAnchor.x || a->fromAnchor.y != b->fromAnchor.y))
        return false;
    if (a->toAnchored && (a->toAnchor.x != b->toAnchor.x || a->toAnchor.y != b->toAnchor.y))
        return false;
    for (int i = 0; i < a->pointCount; i++)
        if (a->points[i].x != b->points[i].x || a->points[i].y != b->points[i].y) return false;
    return true;
}

static bool SnapshotMatches(const DocSnapshot *snap, const Document *doc)
{
    if (snap->count != doc->count || snap->connCount != doc->connCount ||
        snap->nextId != doc->nextId || snap->page != doc->page)
        return false;
    for (int i = 0; i < snap->count; i++)
        if (!ShapesEqual(&snap->shapes[i], &doc->shapes[i])) return false;
    for (int i = 0; i < snap->connCount; i++)
        if (!ConnectionsEqual(&snap->conns[i], &doc->conns[i])) return false;
    return true;
}

// ---------- Pilas de fotos ----------

static void StackClear(SnapshotStack *stack)
{
    for (int i = 0; i < stack->count; i++) SnapshotFree(&stack->items[i]);
    stack->count = 0;
}

static void StackFree(SnapshotStack *stack)
{
    StackClear(stack);
    free(stack->items);
    stack->items    = NULL;
    stack->capacity = 0;
}

// Añade una foto (la pila se queda con ella). Si se supera el límite, se olvida la más antigua
static void StackPush(SnapshotStack *stack, DocSnapshot snap)
{
    if (stack->count == HISTORY_LIMIT) {
        SnapshotFree(&stack->items[0]);
        memmove(&stack->items[0], &stack->items[1], (size_t)(stack->count - 1) * sizeof stack->items[0]);
        stack->count--;
    }
    if (stack->count == stack->capacity) {
        int newCapacity = (stack->capacity == 0) ? 16 : stack->capacity * 2;
        DocSnapshot *grown = realloc(stack->items, (size_t)newCapacity * sizeof *grown);
        if (grown == NULL) { SnapshotFree(&snap); return; }
        stack->items    = grown;
        stack->capacity = newCapacity;
    }
    stack->items[stack->count++] = snap;
}

static DocSnapshot StackPop(SnapshotStack *stack)
{
    return stack->items[--stack->count];
}

// ---------- Funciones públicas ----------

void HistoryInit(History *h, const Document *doc)
{
    memset(h, 0, sizeof *h);
    SnapshotTake(&h->current, doc);
}

void HistoryFree(History *h)
{
    StackFree(&h->undo);
    StackFree(&h->redo);
    SnapshotFree(&h->current);
}

void HistoryTrack(History *h, const Document *doc)
{
    if (SnapshotMatches(&h->current, doc)) return;   // nada nuevo

    DocSnapshot now;
    if (!SnapshotTake(&now, doc)) return;

    now.stateId = ++h->lastStateId;
    StackPush(&h->undo, h->current);   // el estado anterior pasa a poder deshacerse
    h->current = now;
    StackClear(&h->redo);              // un cambio nuevo anula lo que se podía rehacer
}

bool HistoryUndo(History *h, Document *doc)
{
    HistoryTrack(h, doc);              // por si hay un cambio aún sin guardar en el historial
    if (h->undo.count == 0) return false;

    DocSnapshot previous = StackPop(&h->undo);
    if (!SnapshotApply(&previous, doc)) { StackPush(&h->undo, previous); return false; }

    StackPush(&h->redo, h->current);
    h->current = previous;
    return true;
}

bool HistoryRedo(History *h, Document *doc)
{
    HistoryTrack(h, doc);
    if (h->redo.count == 0) return false;

    DocSnapshot next = StackPop(&h->redo);
    if (!SnapshotApply(&next, doc)) { StackPush(&h->redo, next); return false; }

    StackPush(&h->undo, h->current);
    h->current = next;
    return true;
}

bool HistoryCanUndo(const History *h) { return h->undo.count > 0; }
bool HistoryCanRedo(const History *h) { return h->redo.count > 0; }
int  HistoryStateId(const History *h) { return h->current.stateId; }
