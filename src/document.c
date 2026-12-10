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

static Vector2 ShapeCenterOf(const Shape *s)
{
    return (Vector2){ s->bounds.x + s->bounds.width / 2, s->bounds.y + s->bounds.height / 2 };
}

// Añade un punto al recorrido, salvo que coincida con el anterior
static void PushPoint(Vector2 *out, int *n, Vector2 p)
{
    if (*n > 0 && out[*n - 1].x == p.x && out[*n - 1].y == p.y) return;
    if (*n < CONN_PATH_MAX) out[(*n)++] = p;
}

// Recorrido "en bruto": del centro del origen al centro del destino, pasando por los dobleces.
// En modo ortogonal se añaden codos para que todos los tramos sean horizontales o verticales
static int RawPath(const Document *doc, const Connection *c, Vector2 out[CONN_PATH_MAX],
                   const Shape **from, const Shape **to)
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return 0;
    *from = &doc->shapes[fromIndex];
    *to   = &doc->shapes[toIndex];

    Vector2 a = ShapeCenterOf(*from), b = ShapeCenterOf(*to);
    int n = 0;
    PushPoint(out, &n, a);

    if (!c->orthogonal) {
        for (int i = 0; i < c->pointCount; i++) PushPoint(out, &n, c->points[i]);
    } else if (c->pointCount == 0) {
        // Sin dobleces: codo doble por la mitad, según la dirección dominante
        if (fabsf(b.x - a.x) >= fabsf(b.y - a.y)) {
            float midX = (a.x + b.x) / 2;
            PushPoint(out, &n, (Vector2){ midX, a.y });
            PushPoint(out, &n, (Vector2){ midX, b.y });
        } else {
            float midY = (a.y + b.y) / 2;
            PushPoint(out, &n, (Vector2){ a.x, midY });
            PushPoint(out, &n, (Vector2){ b.x, midY });
        }
    } else {
        // Con dobleces: cada doblez es una esquina; entre dos puntos, primero en horizontal
        Vector2 prev = a;
        for (int i = 0; i < c->pointCount; i++) {
            Vector2 q = c->points[i];
            PushPoint(out, &n, (Vector2){ q.x, prev.y });
            PushPoint(out, &n, q);
            prev = q;
        }
        PushPoint(out, &n, (Vector2){ b.x, prev.y });
    }

    PushPoint(out, &n, b);
    if (n < 2) { out[1] = b; n = 2; }   // símbolos en el mismo sitio (caso extremo)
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

// Recorrido en bruto sin los puntos que caen dentro de los símbolos de los extremos.
// Queda así: out[0] dentro del origen, out[n-1] dentro del destino y el resto fuera de ambos.
// (Por ejemplo, un codo ortogonal que cae dentro del símbolo se descarta)
static int TrimmedPath(const Document *doc, const Connection *c, Vector2 out[CONN_PATH_MAX],
                       const Shape **from, const Shape **to)
{
    Vector2 raw[CONN_PATH_MAX];
    int n = RawPath(doc, c, raw, from, to);
    if (n < 2) return 0;

    int first = 1;                                   // primer punto fuera del origen
    while (first < n - 1 && ShapeHitTest(*from, raw[first])) first++;
    int last = n - 2;                                // último punto fuera del destino
    while (last >= first && ShapeHitTest(*to, raw[last])) last--;

    int m = 0;
    out[m++] = raw[first - 1];
    for (int i = first; i <= last; i++) out[m++] = raw[i];
    out[m++] = raw[last + 1];
    return m;
}

int DocConnectionPath(const Document *doc, const Connection *c, Vector2 out[CONN_PATH_MAX])
{
    const Shape *from, *to;
    int n = TrimmedPath(doc, c, out, &from, &to);
    if (n < 2) return 0;

    // Los extremos se recortan en el contorno de cada símbolo
    Vector2 first = ExitPoint(from, out[0], out[1]);
    Vector2 last  = ExitPoint(to,   out[n - 1], out[n - 2]);
    out[0]     = first;
    out[n - 1] = last;
    return n;
}

static Vector2 SegmentNormal(Vector2 a, Vector2 b)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = sqrtf(dx * dx + dy * dy);
    return (len > 0.0f) ? (Vector2){ -dy / len, dx / len } : (Vector2){ 0, 0 };
}

static void PushSide(Vector2 *out, int *n, Vector2 center, Vector2 offset, float distance)
{
    if (*n < CONN_SIDE_MAX)
        out[(*n)++] = (Vector2){ center.x + offset.x * distance, center.y + offset.y * distance };
}

bool DocConnectionSidePaths(const Document *doc, const Connection *c,
                            Vector2 left[CONN_SIDE_MAX], int *leftCount,
                            Vector2 right[CONN_SIDE_MAX], int *rightCount)
{
    const Shape *from, *to;
    Vector2 center[CONN_PATH_MAX];
    int n = TrimmedPath(doc, c, center, &from, &to);
    *leftCount = *rightCount = 0;
    if (n < 2) return false;

    const float g = CONN_DOUBLE_GAP;
    int nl = 0, nr = 0;

    for (int i = 0; i < n; i++) {
        if (i == 0 || i == n - 1) {
            // Extremos: desplazamiento perpendicular al único tramo que los toca
            Vector2 nrm = (i == 0) ? SegmentNormal(center[0], center[1])
                                   : SegmentNormal(center[n - 2], center[n - 1]);
            PushSide(left,  &nl, center[i], nrm,  g);
            PushSide(right, &nr, center[i], nrm, -g);
            continue;
        }

        // Esquina: normales de los dos tramos y su bisectriz
        Vector2 n1  = SegmentNormal(center[i - 1], center[i]);
        Vector2 n2  = SegmentNormal(center[i], center[i + 1]);
        Vector2 sum = { n1.x + n2.x, n1.y + n2.y };
        float   len = sqrtf(sum.x * sum.x + sum.y * sum.y);
        float   cosHalf = (len > 0.001f) ? (sum.x * n1.x + sum.y * n1.y) / len : 0.0f;

        if (cosHalf >= 0.5f) {
            // Esquina suave: las dos líneas se cortan en la bisectriz ("inglete")
            Vector2 miter = { sum.x / len / cosHalf, sum.y / len / cosHalf };
            PushSide(left,  &nl, center[i], miter,  g);
            PushSide(right, &nr, center[i], miter, -g);
        } else {
            // Esquina muy cerrada: el lado de fuera se recorta en bisel (dos puntos)
            // y el de dentro va al punto de corte, limitado para que no se dispare
            Vector2 dir2 = { center[i + 1].x - center[i].x, center[i + 1].y - center[i].y };
            bool    leftIsInner = (n1.x * dir2.x + n1.y * dir2.y) > 0.0f;
            float   limit = (cosHalf > 0.25f) ? 1.0f / cosHalf : 4.0f;
            Vector2 miter = (len > 0.001f) ? (Vector2){ sum.x / len * limit, sum.y / len * limit } : n1;

            if (leftIsInner) {
                PushSide(left,  &nl, center[i], miter, g);
                PushSide(right, &nr, center[i], n1, -g);
                PushSide(right, &nr, center[i], n2, -g);
            } else {
                PushSide(left,  &nl, center[i], n1, g);
                PushSide(left,  &nl, center[i], n2, g);
                PushSide(right, &nr, center[i], miter, -g);
            }
        }
    }

    // Cada línea se corta en su propio punto de cruce con el contorno de cada símbolo
    left[0]       = ExitPoint(from, left[0],       left[1]);
    right[0]      = ExitPoint(from, right[0],      right[1]);
    left[nl - 1]  = ExitPoint(to,   left[nl - 1],  left[nl - 2]);
    right[nr - 1] = ExitPoint(to,   right[nr - 1], right[nr - 2]);

    *leftCount  = nl;
    *rightCount = nr;
    return true;
}

int DocConnectionInsertIndex(const Document *doc, const Connection *c, Vector2 point)
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return 0;

    // Puntos de control: centro del origen, dobleces y centro del destino
    Vector2 control[CONN_MAX_POINTS + 2];
    int n = 0;
    control[n++] = ShapeCenterOf(&doc->shapes[fromIndex]);
    for (int i = 0; i < c->pointCount; i++) control[n++] = c->points[i];
    control[n++] = ShapeCenterOf(&doc->shapes[toIndex]);

    int   best = 0;
    float bestDistance = 1e9f;
    for (int i = 0; i + 1 < n; i++) {
        float d = PathDistance(&control[i], 2, point);
        if (d < bestDistance) { bestDistance = d; best = i; }
    }
    return best;   // el doblez nuevo va entre control[best] y control[best + 1]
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
