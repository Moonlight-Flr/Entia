#include <math.h>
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
    free(doc->conns);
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

    // Primero, las conexiones que llegan o salen de este símbolo
    int id = doc->shapes[index].id;
    for (int i = doc->connCount - 1; i >= 0; i--)
        if (doc->conns[i].fromId == id || doc->conns[i].toId == id) DocRemoveConnectionAt(doc, i);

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

// ---------- Conexiones ----------

Connection *DocAddConnection(Document *doc, int fromId, int toId, ConnKind kind)
{
    if (doc->connCount == doc->connCapacity) {
        int newCapacity = (doc->connCapacity == 0) ? DOC_INITIAL_CAPACITY : doc->connCapacity * 2;
        Connection *grown = realloc(doc->conns, (size_t)newCapacity * sizeof *grown);
        if (grown == NULL) return NULL;
        doc->conns        = grown;
        doc->connCapacity = newCapacity;
    }
    Connection *c = &doc->conns[doc->connCount++];
    ConnectionInit(c, doc->nextId++, fromId, toId, kind);
    return c;
}

void DocRemoveConnectionAt(Document *doc, int index)
{
    if (index < 0 || index >= doc->connCount) return;
    memmove(&doc->conns[index], &doc->conns[index + 1],
            (size_t)(doc->connCount - index - 1) * sizeof doc->conns[0]);
    doc->connCount--;
}

int DocFindConnectionById(const Document *doc, int id)
{
    for (int i = 0; i < doc->connCount; i++)
        if (doc->conns[i].id == id) return i;
    return -1;
}

bool DocSetConnections(Document *doc, const Connection *conns, int count)
{
    if (count > doc->connCapacity) {
        Connection *grown = realloc(doc->conns, (size_t)count * sizeof *grown);
        if (grown == NULL) return false;
        doc->conns        = grown;
        doc->connCapacity = count;
    }
    if (count > 0) memcpy(doc->conns, conns, (size_t)count * sizeof *conns);
    doc->connCount = count;
    return true;
}

int DocConnectionPath(const Document *doc, const Connection *c, Vector2 out[CONN_PATH_MAX])
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return 0;

    const Shape *from = &doc->shapes[fromIndex];
    const Shape *to   = &doc->shapes[toIndex];
    Vector2 fromCenter = { from->bounds.x + from->bounds.width / 2, from->bounds.y + from->bounds.height / 2 };
    Vector2 toCenter   = { to->bounds.x + to->bounds.width / 2,     to->bounds.y + to->bounds.height / 2 };

    // Cada extremo apunta hacia el punto vecino del recorrido (un doblez o el otro símbolo)
    Vector2 firstTarget = (c->pointCount > 0) ? c->points[0] : toCenter;
    Vector2 lastTarget  = (c->pointCount > 0) ? c->points[c->pointCount - 1] : fromCenter;

    int n = 0;
    out[n++] = ShapeBoundaryPoint(from, firstTarget);
    for (int i = 0; i < c->pointCount; i++) out[n++] = c->points[i];
    out[n++] = ShapeBoundaryPoint(to, lastTarget);
    return n;
}

// Punto donde la línea que va de 'inside' (dentro del símbolo) a 'outside' cruza su contorno.
// Se busca por bisección usando la forma real del símbolo, así sirve para cualquier figura
static Vector2 ExitPoint(const Shape *s, Vector2 inside, Vector2 outside)
{
    if (!ShapeHitTest(s, inside) || ShapeHitTest(s, outside))
        return ShapeBoundaryPoint(s, outside);   // caso raro (símbolos solapados): aproximación

    Vector2 a = inside, b = outside;
    for (int i = 0; i < 24; i++) {
        Vector2 mid = { (a.x + b.x) / 2, (a.y + b.y) / 2 };
        if (ShapeHitTest(s, mid)) a = mid; else b = mid;
    }
    return b;
}

int DocConnectionSidePaths(const Document *doc, const Connection *c,
                           Vector2 left[CONN_PATH_MAX], Vector2 right[CONN_PATH_MAX])
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return 0;
    const Shape *from = &doc->shapes[fromIndex];
    const Shape *to   = &doc->shapes[toIndex];

    // Recorrido central sin recortar: centro del origen, dobleces, centro del destino
    Vector2 center[CONN_PATH_MAX];
    int n = 0;
    center[n++] = (Vector2){ from->bounds.x + from->bounds.width / 2, from->bounds.y + from->bounds.height / 2 };
    for (int i = 0; i < c->pointCount; i++) center[n++] = c->points[i];
    center[n++] = (Vector2){ to->bounds.x + to->bounds.width / 2, to->bounds.y + to->bounds.height / 2 };

    // Cada vértice se desplaza a un lado y al otro, en perpendicular a los tramos que lo tocan
    for (int i = 0; i < n; i++) {
        Vector2 a = center[(i > 0) ? i - 1 : i];
        Vector2 b = center[(i < n - 1) ? i + 1 : i];
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = sqrtf(dx * dx + dy * dy);
        Vector2 nrm = (len > 0.0f) ? (Vector2){ -dy / len * CONN_DOUBLE_GAP, dx / len * CONN_DOUBLE_GAP }
                                   : (Vector2){ 0, 0 };
        left[i]  = (Vector2){ center[i].x + nrm.x, center[i].y + nrm.y };
        right[i] = (Vector2){ center[i].x - nrm.x, center[i].y - nrm.y };
    }

    // Cada línea se corta en su propio punto de cruce con el contorno de cada símbolo
    left[0]      = ExitPoint(from, left[0],      left[1]);
    right[0]     = ExitPoint(from, right[0],     right[1]);
    left[n - 1]  = ExitPoint(to,   left[n - 1],  left[n - 2]);
    right[n - 1] = ExitPoint(to,   right[n - 1], right[n - 2]);
    return n;
}

int DocHitTestConnection(const Document *doc, Vector2 point, float tolerance)
{
    Vector2 path[CONN_PATH_MAX];
    for (int i = doc->connCount - 1; i >= 0; i--) {
        int n = DocConnectionPath(doc, &doc->conns[i], path);
        if (n >= 2 && PathDistance(path, n, point) <= tolerance) return i;
    }
    return -1;
}
