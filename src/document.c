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
