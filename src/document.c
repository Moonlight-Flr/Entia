#include <stdlib.h>
#include <string.h>
#include "document.h"

#define DOC_INITIAL_CAPACITY 32

void DocInit(Document *doc, PageSize page)
{
    memset(doc, 0, sizeof *doc);
    doc->page   = page;
    doc->nextId = 1;
}

void DocFree(Document *doc)
{
    free(doc->shapes);
    memset(doc, 0, sizeof *doc);
}

// Garantiza espacio para un símbolo más (duplica la capacidad cuando se llena)
static bool EnsureCapacity(Document *doc)
{
    if (doc->count < doc->capacity) return true;

    int    newCapacity = (doc->capacity == 0) ? DOC_INITIAL_CAPACITY : doc->capacity * 2;
    Shape *grown = realloc(doc->shapes, (size_t)newCapacity * sizeof *grown);
    if (grown == NULL) return false;

    doc->shapes   = grown;
    doc->capacity = newCapacity;
    return true;
}

Shape *DocAddShape(Document *doc, ShapeType type, Vector2 center)
{
    if (!EnsureCapacity(doc)) return NULL;

    Shape *s = &doc->shapes[doc->count++];
    ShapeInit(s, doc->nextId++, type, center);
    return s;
}

void DocRemoveShapeAt(Document *doc, int index)
{
    if (index < 0 || index >= doc->count) return;

    // Se desplazan los siguientes una posición para no dejar huecos (se conserva el orden)
    memmove(&doc->shapes[index], &doc->shapes[index + 1],
            (size_t)(doc->count - index - 1) * sizeof doc->shapes[0]);
    doc->count--;
}

int DocFindById(const Document *doc, int id)
{
    for (int i = 0; i < doc->count; i++)
        if (doc->shapes[i].id == id) return i;
    return -1;
}

int DocHitTest(const Document *doc, Vector2 point)
{
    // De atrás hacia delante: los últimos se dibujan encima, así que tienen prioridad
    for (int i = doc->count - 1; i >= 0; i--)
        if (ShapeHitTest(&doc->shapes[i], point)) return i;
    return -1;
}

bool DocSetShapes(Document *doc, const Shape *shapes, int count)
{
    if (count > doc->capacity) {
        Shape *grown = realloc(doc->shapes, (size_t)count * sizeof *grown);
        if (grown == NULL) return false;
        doc->shapes   = grown;
        doc->capacity = count;
    }
    if (count > 0) memcpy(doc->shapes, shapes, (size_t)count * sizeof *shapes);
    doc->count = count;
    return true;
}
