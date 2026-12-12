// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "document.h"

#define DOC_INITIAL_CAPACITY 32

static float SegLength(Vector2 a, Vector2 b);

void DocInit(Document *doc, PageSize page)
{
    memset(doc, 0, sizeof *doc);
    doc->page   = page;
    doc->nextId = 1;
}

void DocSetPage(Document *doc, PageSize page)
{
    doc->page = page;
    Vector2 size = PageGetSize(page);

    for (int i = 0; i < doc->count; i++) {
        Shape    *s = &doc->shapes[i];
        Rectangle v = ShapeVisualBounds(s);
        float dx = 0.0f, dy = 0.0f;
        if (v.x + v.width  > size.x) dx = size.x - (v.x + v.width);
        if (v.y + v.height > size.y) dy = size.y - (v.y + v.height);
        if (v.x + dx < 0.0f) dx = -v.x;   // (si fuera más grande que la hoja, queda pegado arriba a la izquierda)
        if (v.y + dy < 0.0f) dy = -v.y;
        s->bounds.x += dx;
        s->bounds.y += dy;
    }
    for (int i = 0; i < doc->connCount; i++) {
        Connection *c = &doc->conns[i];
        for (int k = 0; k < c->pointCount; k++) {
            if (c->points[k].x > size.x) c->points[k].x = size.x;
            if (c->points[k].y > size.y) c->points[k].y = size.y;
        }
    }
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

// Punto de control de un extremo: el punto fijado en el contorno o, si no, el centro
static Vector2 EndControl(const Shape *s, bool anchored, Vector2 anchor)
{
    return anchored ? ShapeLocalToWorld(s, anchor) : ShapeCenterOf(s);
}

// ¿El primer tramo que sale de un punto fijado debe ser horizontal? Depende del lado del
// símbolo donde esté: los lados izquierdo y derecho salen en horizontal; arriba y abajo, en vertical
static bool AnchorLeavesHorizontally(const Shape *s, Vector2 anchor)
{
    Vector2 axis = (fabsf(anchor.x) >= fabsf(anchor.y)) ? (Vector2){ 1, 0 } : (Vector2){ 0, 1 };
    float   cs = cosf(s->rotation * 0.0174532925f), sn = sinf(s->rotation * 0.0174532925f);
    Vector2 r  = { axis.x * cs - axis.y * sn, axis.x * sn + axis.y * cs };
    return fabsf(r.x) >= fabsf(r.y);
}

// ¿Se puede unir en modo ortogonal con una sola recta (sin codos)? Pasa cuando los dos
// símbolos están "de frente": sus alturas se solapan (recta horizontal) o sus anchuras
// (recta vertical). Un extremo fijado obliga a usar su altura (o su x). Devuelve los dos
// puntos de la recta (dentro de cada símbolo si su extremo es automático)
static bool StraightOrtho(const Shape *from, const Shape *to, const Connection *c,
                          Vector2 a, Vector2 b, bool horizontal, Vector2 *outA, Vector2 *outB)
{
    // Que la recta no pase rozando el borde (con línea doble, que quepan las dos líneas)
    const float margin = c->doubleLine ? CONN_DOUBLE_GAP + 3.0f : 2.0f;
    Rectangle ra = ShapeVisualBounds(from), rb = ShapeVisualBounds(to);
    float loA = horizontal ? ra.y : ra.x, hiA = horizontal ? ra.y + ra.height : ra.x + ra.width;
    float loB = horizontal ? rb.y : rb.x, hiB = horizontal ? rb.y + rb.height : rb.x + rb.width;
    float va = horizontal ? a.y : a.x, vb = horizontal ? b.y : b.x;

    // Los extremos fijados tienen que salir en esa dirección
    if (c->fromAnchored && AnchorLeavesHorizontally(from, c->fromAnchor) != horizontal) return false;
    if (c->toAnchored   && AnchorLeavesHorizontally(to,   c->toAnchor)   != horizontal) return false;

    float level;
    if (c->fromAnchored && c->toAnchored) {
        if (fabsf(va - vb) > 0.01f) return false;
        level = va;
    } else if (c->fromAnchored) {
        if (va < loB + margin || va > hiB - margin) return false;
        level = va;
    } else if (c->toAnchored) {
        if (vb < loA + margin || vb > hiA - margin) return false;
        level = vb;
    } else {
        float lo = fmaxf(loA, loB) + margin, hi = fminf(hiA, hiB) - margin;
        if (lo > hi) return false;
        level = (va + vb) / 2;
        if (level < lo) level = lo;
        if (level > hi) level = hi;
    }

    *outA = c->fromAnchored ? a : (horizontal ? (Vector2){ a.x, level } : (Vector2){ level, a.y });
    *outB = c->toAnchored   ? b : (horizontal ? (Vector2){ b.x, level } : (Vector2){ level, b.y });
    // Un extremo automático empieza dentro de su símbolo (luego se recorta en el contorno)
    if (!c->fromAnchored && !ShapeHitTest(from, *outA)) return false;
    if (!c->toAnchored   && !ShapeHitTest(to,   *outB)) return false;
    return true;
}

// Quita los puntos intermedios que quedan en línea recta con sus vecinos (sin cambiar el
// dibujo). Así una línea recta tiene un solo tramo y se mueve entera
static int RemoveCollinear(Vector2 *p, int n)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m >= 1 && i + 1 < n) {
            Vector2 a = p[m - 1], q = p[i], b = p[i + 1];
            float abx = b.x - a.x, aby = b.y - a.y;
            float len = sqrtf(abx * abx + aby * aby);
            float cross = (q.x - a.x) * aby - (q.y - a.y) * abx;
            float dot1  = (q.x - a.x) * abx + (q.y - a.y) * aby;   // q entre a y b
            float dot2  = (b.x - q.x) * abx + (b.y - q.y) * aby;
            if (len > 0.0f && fabsf(cross) / len < 0.01f && dot1 >= 0.0f && dot2 >= 0.0f) continue;
        }
        p[m++] = p[i];
    }
    return m;
}

// Recorrido "en bruto": del origen al destino (centros o puntos fijados), pasando por los
// dobleces. En modo ortogonal se añaden codos para que todos los tramos sean horizontales o verticales
static int RawPath(const Document *doc, const Connection *c, Vector2 out[CONN_PATH_MAX],
                   const Shape **from, const Shape **to)
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return 0;
    *from = &doc->shapes[fromIndex];
    *to   = &doc->shapes[toIndex];

    Vector2 a = EndControl(*from, c->fromAnchored, c->fromAnchor);
    Vector2 b = EndControl(*to,   c->toAnchored,   c->toAnchor);
    int n = 0;
    PushPoint(out, &n, a);

    if (!c->orthogonal) {
        for (int i = 0; i < c->pointCount; i++) PushPoint(out, &n, c->points[i]);
    } else if (c->pointCount == 0) {
        // Sin dobleces: cada extremo sale en horizontal o en vertical (según el lado donde
        // está fijado o, si no lo está, según la dirección dominante) y se unen con uno o dos codos
        bool dominantH = fabsf(b.x - a.x) >= fabsf(b.y - a.y);
        bool hA = c->fromAnchored ? AnchorLeavesHorizontally(*from, c->fromAnchor) : dominantH;
        bool hB = c->toAnchored   ? AnchorLeavesHorizontally(*to,   c->toAnchor)   : dominantH;

        // Si los símbolos están de frente, una sola recta (primero en la dirección dominante)
        Vector2 sa, sb;
        if (StraightOrtho(*from, *to, c, a, b, dominantH, &sa, &sb) ||
            StraightOrtho(*from, *to, c, a, b, !dominantH, &sa, &sb)) {
            out[0] = sa;
            out[1] = sb;
            return 2;
        }

        if (hA && hB) {
            float midX = (a.x + b.x) / 2;
            PushPoint(out, &n, (Vector2){ midX, a.y });
            PushPoint(out, &n, (Vector2){ midX, b.y });
        } else if (!hA && !hB) {
            float midY = (a.y + b.y) / 2;
            PushPoint(out, &n, (Vector2){ a.x, midY });
            PushPoint(out, &n, (Vector2){ b.x, midY });
        } else if (hA) {
            PushPoint(out, &n, (Vector2){ b.x, a.y });   // sale en horizontal, llega en vertical
        } else {
            PushPoint(out, &n, (Vector2){ a.x, b.y });   // sale en vertical, llega en horizontal
        }
    } else {
        // Con dobleces: cada doblez es una esquina; entre dos puntos, primero en horizontal
        // (salvo que el extremo fijado pida salir o llegar en vertical/horizontal)
        bool firstVertical = c->fromAnchored && !AnchorLeavesHorizontally(*from, c->fromAnchor);
        bool lastHorizontal = c->toAnchored && AnchorLeavesHorizontally(*to, c->toAnchor);
        Vector2 prev = a;
        for (int i = 0; i < c->pointCount; i++) {
            Vector2 q = c->points[i];
            if (i == 0 && firstVertical) PushPoint(out, &n, (Vector2){ prev.x, q.y });
            else                         PushPoint(out, &n, (Vector2){ q.x, prev.y });
            PushPoint(out, &n, q);
            prev = q;
        }
        if (lastHorizontal) PushPoint(out, &n, (Vector2){ prev.x, b.y });
        else                PushPoint(out, &n, (Vector2){ b.x, prev.y });
    }

    PushPoint(out, &n, b);
    if (n < 2) { out[1] = b; n = 2; }   // símbolos en el mismo sitio (caso extremo)
    return RemoveCollinear(out, n);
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

    // (un extremo fijado ya está en el contorno: no se recorta)
    int first = 1;                                   // primer punto fuera del origen
    if (!c->fromAnchored)
        while (first < n - 1 && ShapeHitTest(*from, raw[first])) first++;
    int last = n - 2;                                // último punto fuera del destino
    if (!c->toAnchored)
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

    // Los extremos automáticos se recortan en el contorno de cada símbolo
    // (los fijados ya están sobre él)
    Vector2 first = c->fromAnchored ? out[0]     : ExitPoint(from, out[0], out[1]);
    Vector2 last  = c->toAnchored   ? out[n - 1] : ExitPoint(to,   out[n - 1], out[n - 2]);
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

// Extremo de una de las dos líneas de una conexión doble. Las dos líneas son siempre rectas
// y paralelas a la del centro (nunca se doblan al final). Cada una termina:
//   - donde entra en el símbolo, si lo toca (viniendo de 'next');
//   - si pasa por fuera (por ejemplo, junto a la punta de un rombo o la esquina de un
//     rectángulo), a la misma altura que el final de la línea central ('cap'), como si
//     las dos acabaran en un corte recto perpendicular
static Vector2 ClipSideEnd(const Shape *s, Vector2 end, Vector2 next, Vector2 cap)
{
    float dx = end.x - next.x, dy = end.y - next.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len <= 0.0f || ShapeHitTest(s, next)) return end;
    Vector2 u = { dx / len, dy / len };

    // Punto de esta línea a la altura del final de la central (el corte perpendicular)
    float   tCap = (cap.x - next.x) * u.x + (cap.y - next.y) * u.y;
    Vector2 atCap = { next.x + u.x * tCap, next.y + u.y * tCap };
    float   limit = tCap + 2.0f * CONN_DOUBLE_GAP;   // no se mete más allá en el símbolo

    // Desde 'next' hacia delante: primer punto dentro y, entre ese y el anterior, el cruce
    float   reach = len + s->bounds.width + s->bounds.height;
    Vector2 outside = next;
    for (int k = 1; k <= 96; k++) {
        float   t = reach * (float)k / 96.0f;
        if (t > limit) break;
        Vector2 q = { next.x + u.x * t, next.y + u.y * t };
        if (ShapeHitTest(s, q)) {
            Vector2 a = q, b = outside;   // a dentro, b fuera
            for (int i = 0; i < 24; i++) {
                Vector2 mid = { (a.x + b.x) / 2, (a.y + b.y) / 2 };
                if (ShapeHitTest(s, mid)) a = mid; else b = mid;
            }
            return b;
        }
        outside = q;
    }

    // No toca el símbolo (o lo tocaría demasiado lejos): corte recto a la altura del centro
    return atCap;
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

    // Final de la línea central en cada extremo (sobre el contorno): ahí se "cortan" las dos
    // líneas cuando pasan por fuera del símbolo
    Vector2 capFrom = c->fromAnchored ? center[0]     : ExitPoint(from, center[0], center[1]);
    Vector2 capTo   = c->toAnchored   ? center[n - 1] : ExitPoint(to, center[n - 1], center[n - 2]);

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

    // Cada línea se corta en su propio cruce con el contorno de cada símbolo
    left[0]       = ClipSideEnd(from, left[0],       left[1],       capFrom);
    right[0]      = ClipSideEnd(from, right[0],      right[1],      capFrom);
    left[nl - 1]  = ClipSideEnd(to,   left[nl - 1],  left[nl - 2],  capTo);
    right[nr - 1] = ClipSideEnd(to,   right[nr - 1], right[nr - 2], capTo);

    *leftCount  = nl;
    *rightCount = nr;
    return true;
}

int DocConnectionInsertIndex(const Document *doc, const Connection *c, Vector2 point)
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return 0;

    // Puntos de control: origen, dobleces y destino
    Vector2 control[CONN_MAX_POINTS + 2];
    int n = 0;
    control[n++] = EndControl(&doc->shapes[fromIndex], c->fromAnchored, c->fromAnchor);
    for (int i = 0; i < c->pointCount; i++) control[n++] = c->points[i];
    control[n++] = EndControl(&doc->shapes[toIndex], c->toAnchored, c->toAnchor);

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

// ---------- Extremos fijados e "imán" a horizontal/vertical ----------

// Punto de control vecino del extremo 'end' (el doblez más cercano o el otro extremo)
static bool NeighborOfEnd(const Document *doc, const Connection *c, int end, Vector2 *out)
{
    if (c->pointCount > 0) {
        *out = (end == CONN_END_FROM) ? c->points[0] : c->points[c->pointCount - 1];
        return true;
    }
    int otherIndex = DocFindById(doc, (end == CONN_END_FROM) ? c->toId : c->fromId);
    if (otherIndex < 0) return false;
    *out = (end == CONN_END_FROM) ? EndControl(&doc->shapes[otherIndex], c->toAnchored, c->toAnchor)
                                  : EndControl(&doc->shapes[otherIndex], c->fromAnchored, c->fromAnchor);
    return true;
}

// Punto del contorno a la altura y = 'level' (horizontal) o en x = 'level' (vertical),
// en el lado indicado (+1 / -1). Devuelve false si esa recta no corta el símbolo
static bool BoundaryOnLine(const Shape *s, bool horizontal, float level, float side, Vector2 *out)
{
    Vector2 c     = ShapeCenterOf(s);
    float   reach = s->bounds.width + s->bounds.height + 10.0f;   // seguro que queda fuera
    Vector2 inside  = horizontal ? (Vector2){ c.x, level } : (Vector2){ level, c.y };
    Vector2 outside = horizontal ? (Vector2){ c.x + side * reach, level }
                                 : (Vector2){ level, c.y + side * reach };
    if (!ShapeHitTest(s, inside)) return false;
    *out = ExitPoint(s, inside, outside);
    return true;
}

bool DocConnectionSetAnchor(const Document *doc, Connection *c, int end, Vector2 mouse, float snap)
{
    int index = DocFindById(doc, (end == CONN_END_FROM) ? c->fromId : c->toId);
    if (index < 0) return false;
    const Shape *s = &doc->shapes[index];
    Vector2 center = ShapeCenterOf(s);

    // Punto del contorno más cercano al ratón: el extremo nunca se despega
    Vector2 p = ShapeNearestBoundaryPoint(s, mouse);

    // Imán: si el tramo hasta el punto vecino queda casi horizontal o casi vertical,
    // se coloca el extremo justo a su altura (o en su misma x) para que quede recto
    Vector2 neighbor;
    if (snap > 0.0f && NeighborOfEnd(doc, c, end, &neighbor)) {
        Vector2 best = p;
        float   bestDelta = snap;
        Vector2 q;
        float   dy = fabsf(p.y - neighbor.y), dx = fabsf(p.x - neighbor.x);
        if (dy < bestDelta &&
            BoundaryOnLine(s, true, neighbor.y, (p.x >= center.x) ? 1.0f : -1.0f, &q) &&
            fabsf(q.x - p.x) + fabsf(q.y - p.y) < 3.0f * snap) {
            best = q; bestDelta = dy;
        }
        if (dx < bestDelta &&
            BoundaryOnLine(s, false, neighbor.x, (p.y >= center.y) ? 1.0f : -1.0f, &q) &&
            fabsf(q.x - p.x) + fabsf(q.y - p.y) < 3.0f * snap) {
            best = q;
        }
        p = best;
    }

    Vector2 local = ShapeWorldToLocal(s, p);
    if (end == CONN_END_FROM) { c->fromAnchored = true; c->fromAnchor = local; }
    else                      { c->toAnchored   = true; c->toAnchor   = local; }
    return true;
}

bool DocConnectionEndControl(const Document *doc, const Connection *c, int end,
                             Vector2 *point, Vector2 *neighbor)
{
    int index = DocFindById(doc, (end == CONN_END_FROM) ? c->fromId : c->toId);
    if (index < 0 || !NeighborOfEnd(doc, c, end, neighbor)) return false;
    *point = (end == CONN_END_FROM) ? EndControl(&doc->shapes[index], c->fromAnchored, c->fromAnchor)
                                    : EndControl(&doc->shapes[index], c->toAnchored, c->toAnchor);
    return true;
}

void DocConnectionClearAnchor(Connection *c, int end)
{
    if (end == CONN_END_FROM) { c->fromAnchored = false; c->fromAnchor = (Vector2){ 0, 0 }; }
    else                      { c->toAnchored   = false; c->toAnchor   = (Vector2){ 0, 0 }; }
}

void DocConnectionSnapBend(const Document *doc, Connection *c, int index, float snap)
{
    if (index < 0 || index >= c->pointCount) return;
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return;

    Vector2 prev = (index == 0) ? EndControl(&doc->shapes[fromIndex], c->fromAnchored, c->fromAnchor)
                                : c->points[index - 1];
    Vector2 next = (index == c->pointCount - 1)
                 ? EndControl(&doc->shapes[toIndex], c->toAnchored, c->toAnchor)
                 : c->points[index + 1];
    Vector2 *q = &c->points[index];

    // Si el doblez queda casi sobre la recta entre sus vecinos (en cualquier ángulo), se
    // coloca justo encima: la línea vuelve a ser recta y, al soltar, el doblez desaparece
    if (!c->orthogonal) {
        float dx = next.x - prev.x, dy = next.y - prev.y;
        float len2 = dx * dx + dy * dy;
        if (len2 > 0.0f) {
            float f = ((q->x - prev.x) * dx + (q->y - prev.y) * dy) / len2;
            Vector2 on = { prev.x + dx * f, prev.y + dy * f };
            if (f > 0.0f && f < 1.0f && SegLength(*q, on) < snap) { *q = on; return; }
        }
    }

    // Cada coordenada se alinea con la del vecino más cercano (si está a menos de 'snap')
    float bestX = snap, bestY = snap, x = q->x, y = q->y;
    if (fabsf(q->x - prev.x) < bestX) { bestX = fabsf(q->x - prev.x); x = prev.x; }
    if (fabsf(q->x - next.x) < bestX) { x = next.x; }
    if (fabsf(q->y - prev.y) < bestY) { bestY = fabsf(q->y - prev.y); y = prev.y; }
    if (fabsf(q->y - next.y) < bestY) { y = next.y; }
    q->x = x;
    q->y = y;
}

// ---------- Etiquetas ----------

#define LABEL_PAD         2.0f     // margen de la caja de la etiqueta alrededor del texto
#define LABEL_MAX_OFFSET 150.0f    // distancia máxima de la etiqueta a su línea

static float SegLength(Vector2 a, Vector2 b)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    return sqrtf(dx * dx + dy * dy);
}

// Punto del recorrido que está a la fracción 't' (0..1) de su longitud, y la dirección
// del tramo en ese punto (vector unitario)
static void PathPointAt(const Vector2 *p, int n, float t, Vector2 *point, Vector2 *dir)
{
    float total = 0.0f;
    for (int i = 0; i + 1 < n; i++) total += SegLength(p[i], p[i + 1]);

    float target = t * total, walked = 0.0f;
    for (int i = 0; i + 1 < n; i++) {
        float len = SegLength(p[i], p[i + 1]);
        if (len <= 0.0f) continue;
        if (walked + len >= target || i + 2 == n) {
            float f = (target - walked) / len;
            if (f < 0.0f) f = 0.0f;
            if (f > 1.0f) f = 1.0f;
            *point = (Vector2){ p[i].x + (p[i + 1].x - p[i].x) * f, p[i].y + (p[i + 1].y - p[i].y) * f };
            *dir   = (Vector2){ (p[i + 1].x - p[i].x) / len, (p[i + 1].y - p[i].y) / len };
            return;
        }
        walked += len;
    }
    *point = p[0];
    *dir   = (Vector2){ 1, 0 };
}

// Punto del recorrido más cercano a 'q' y su fracción 't' de la longitud total
static Vector2 PathNearest(const Vector2 *p, int n, Vector2 q, float *t)
{
    float   total = 0.0f, walked = 0.0f, bestWalk = 0.0f, bestDist = 1e30f;
    Vector2 best = p[0];
    for (int i = 0; i + 1 < n; i++) total += SegLength(p[i], p[i + 1]);

    for (int i = 0; i + 1 < n; i++) {
        Vector2 a = p[i], b = p[i + 1];
        float   len = SegLength(a, b);
        float   f = 0.0f;
        if (len > 0.0f) {
            f = ((q.x - a.x) * (b.x - a.x) + (q.y - a.y) * (b.y - a.y)) / (len * len);
            if (f < 0.0f) f = 0.0f;
            if (f > 1.0f) f = 1.0f;
        }
        Vector2 c = { a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f };
        float   d = (c.x - q.x) * (c.x - q.x) + (c.y - q.y) * (c.y - q.y);
        if (d < bestDist) { bestDist = d; best = c; bestWalk = walked + f * len; }
        walked += len;
    }
    *t = (total > 0.0f) ? bestWalk / total : 0.5f;
    return best;
}

// Centro de la etiqueta, para un bloque de texto de ancho 'w' y alto 'h'
static bool LabelCenter(const Document *doc, const Connection *c, float w, float h, Vector2 *out)
{
    Vector2 path[CONN_PATH_MAX];
    int n = DocConnectionPath(doc, c, path);
    if (n < 2) return false;

    if (c->labelPlaced) {
        Vector2 point, dir;
        PathPointAt(path, n, c->labelT, &point, &dir);
        *out = (Vector2){ point.x + c->labelOffset.x, point.y + c->labelOffset.y };
        return true;
    }

    // Automática: en el centro de la línea, a un lado (encima, o a la derecha si es vertical),
    // a la distancia justa para que el texto no toque la línea
    Vector2 point, dir;
    PathPointAt(path, n, 0.5f, &point, &dir);
    Vector2 normal = { dir.y, -dir.x };
    if (normal.y > 0.0f || (normal.y == 0.0f && normal.x < 0.0f)) normal = (Vector2){ -normal.x, -normal.y };
    float extent = fabsf(normal.x) * w / 2 + fabsf(normal.y) * h / 2 + CONN_LABEL_GAP;
    *out = (Vector2){ point.x + normal.x * extent, point.y + normal.y * extent };
    return true;
}

bool DocConnectionLabelLayout(const Document *doc, const Connection *c, TextLayout *out)
{
    float size = (c->labelSize > 0.0f) ? c->labelSize : CONN_LABEL_FONT;
    TextLayoutBuild(out, c->label, size, false, 1e9f);   // sin cortar líneas
    float w = TextLayoutWidth(out), h = TextLayoutHeight(out);

    Vector2 center;
    if (!LabelCenter(doc, c, w, h, &center)) return false;

    float y = center.y - h / 2;
    for (int i = 0; i < out->count; i++) {
        out->lines[i].x = center.x - out->lines[i].width / 2;
        out->lines[i].y = y;
        y += out->lineHeight;
    }
    return true;
}

Rectangle DocConnectionLabelBounds(const Document *doc, const Connection *c)
{
    TextLayout layout;
    if (!DocConnectionLabelLayout(doc, c, &layout)) return (Rectangle){ 0, 0, 0, 0 };

    float w = TextLayoutWidth(&layout), h = TextLayoutHeight(&layout);
    if (w < 8.0f) w = 8.0f;   // etiqueta vacía: caja mínima
    float cx = layout.lines[0].x + layout.lines[0].width / 2;
    float top = layout.lines[0].y;
    return (Rectangle){ cx - w / 2 - LABEL_PAD, top - LABEL_PAD, w + 2 * LABEL_PAD, h + 2 * LABEL_PAD };
}

int DocHitTestLabel(const Document *doc, Vector2 point)
{
    for (int i = doc->connCount - 1; i >= 0; i--) {
        const Connection *c = &doc->conns[i];
        if (c->label[0] != '\0' && CheckCollisionPointRec(point, DocConnectionLabelBounds(doc, c)))
            return i;
    }
    return -1;
}

void DocConnectionMoveLabel(const Document *doc, Connection *c, Vector2 center)
{
    Vector2 path[CONN_PATH_MAX];
    int n = DocConnectionPath(doc, c, path);
    if (n < 2) return;

    float   t;
    Vector2 anchor = PathNearest(path, n, center, &t);
    Vector2 offset = { center.x - anchor.x, center.y - anchor.y };
    float   len = sqrtf(offset.x * offset.x + offset.y * offset.y);
    if (len > LABEL_MAX_OFFSET) {   // que no se aleje demasiado de su línea
        offset.x *= LABEL_MAX_OFFSET / len;
        offset.y *= LABEL_MAX_OFFSET / len;
    }
    c->labelPlaced = true;
    c->labelT      = t;
    c->labelOffset = offset;
}

// ---------- Limpiar dobleces sobrantes ----------

void DocConnectionSimplify(const Document *doc, Connection *c)
{
    int fromIndex = DocFindById(doc, c->fromId);
    int toIndex   = DocFindById(doc, c->toId);
    if (fromIndex < 0 || toIndex < 0) return;

    bool removed = true;
    while (removed && c->pointCount > 0) {
        removed = false;
        for (int i = 0; i < c->pointCount; i++) {
            Vector2 prev = (i == 0) ? EndControl(&doc->shapes[fromIndex], c->fromAnchored, c->fromAnchor)
                                    : c->points[i - 1];
            Vector2 next = (i == c->pointCount - 1)
                         ? EndControl(&doc->shapes[toIndex], c->toAnchored, c->toAnchor)
                         : c->points[i + 1];
            Vector2 q = c->points[i];

            // Doblez encima de su vecino: sobra
            bool redundant = SegLength(q, prev) < 0.5f || SegLength(q, next) < 0.5f;

            if (!redundant && c->orthogonal) {
                // Ortogonal: sobra si está en la misma horizontal o vertical que sus dos vecinos
                bool sameH = fabsf(q.y - prev.y) < 0.5f && fabsf(q.y - next.y) < 0.5f;
                bool sameV = fabsf(q.x - prev.x) < 0.5f && fabsf(q.x - next.x) < 0.5f;
                redundant = sameH || sameV;
            } else if (!redundant) {
                // Libre: sobra si está en la recta entre sus vecinos
                Vector2 tmp[3] = { prev, q, next };
                redundant = RemoveCollinear(tmp, 3) == 2;
            }

            if (redundant) {
                ConnectionRemovePoint(c, i);
                removed = true;
                break;
            }
        }
    }
}

// ---------- Mover un tramo en paralelo ----------

bool DocConnectionMaterialize(const Document *doc, const Connection *c, Connection *out,
                              Vector2 path[CONN_PATH_MAX], int *count)
{
    int n = DocConnectionPath(doc, c, path);
    if (n < 2 || n - 2 > CONN_MAX_POINTS) return false;

    const Shape *from = &doc->shapes[DocFindById(doc, c->fromId)];
    const Shape *to   = &doc->shapes[DocFindById(doc, c->toId)];

    *out = *c;
    out->fromAnchored = true;
    out->fromAnchor   = ShapeWorldToLocal(from, path[0]);
    out->toAnchored   = true;
    out->toAnchor     = ShapeWorldToLocal(to, path[n - 1]);
    out->pointCount   = n - 2;
    for (int i = 1; i < n - 1; i++) out->points[i - 1] = path[i];
    *count = n;
    return true;
}

// Punto del contorno del símbolo sobre la recta que pasa por 'p' con dirección 'dir',
// en el lado que mira hacia 'toward'. Devuelve false si la recta no corta el símbolo
static bool LineBoundaryPoint(const Shape *s, Vector2 p, Vector2 dir, Vector2 toward, Vector2 *out)
{
    Vector2 c     = ShapeCenterOf(s);
    float   reach = s->bounds.width + s->bounds.height;

    // Punto de la recta más cercano al centro y, desde ahí, el primer punto que cae dentro
    float   t0 = (c.x - p.x) * dir.x + (c.y - p.y) * dir.y;
    Vector2 inside = { 0, 0 };
    bool    found  = false;
    for (int i = 0; i <= 64 && !found; i++) {
        float step = reach * (float)i / 64.0f;
        for (int sign = -1; sign <= 1 && !found; sign += 2) {
            Vector2 q = { p.x + dir.x * (t0 + sign * step), p.y + dir.y * (t0 + sign * step) };
            if (ShapeHitTest(s, q)) { inside = q; found = true; }
        }
    }
    if (!found || ShapeHitTest(s, toward)) return false;

    float side = ((toward.x - inside.x) * dir.x + (toward.y - inside.y) * dir.y >= 0.0f) ? 1.0f : -1.0f;
    Vector2 far = { inside.x + dir.x * side * 2.0f * reach, inside.y + dir.y * side * 2.0f * reach };
    *out = ExitPoint(s, inside, far);
    return true;
}

bool DocConnectionShiftSegment(const Document *doc, const Connection *base,
                               const Vector2 *path, int count, int segment, float offset,
                               Connection *out)
{
    if (segment < 0 || segment + 1 >= count) return false;
    int fromIndex = DocFindById(doc, base->fromId);
    int toIndex   = DocFindById(doc, base->toId);
    if (fromIndex < 0 || toIndex < 0) return false;

    Vector2 a = path[segment], b = path[segment + 1];
    float   len = SegLength(a, b);
    if (len <= 0.0f) return false;
    Vector2 dir = { (b.x - a.x) / len, (b.y - a.y) / len };
    Vector2 nrm = { -dir.y, dir.x };
    Vector2 a2  = { a.x + nrm.x * offset, a.y + nrm.y * offset };
    Vector2 b2  = { b.x + nrm.x * offset, b.y + nrm.y * offset };

    *out = *base;
    Vector2 page = PageGetSize(doc->page);
    Vector2 moved[2] = { a2, b2 };
    int     ends[2]  = { segment, segment + 1 };

    for (int k = 0; k < 2; k++) {
        int     i = ends[k];
        Vector2 other = moved[1 - k];
        if (i == 0 || i == count - 1) {
            // Extremo: se desliza por el contorno manteniendo la dirección del tramo
            const Shape *s = &doc->shapes[(i == 0) ? fromIndex : toIndex];
            Vector2 q;
            if (!LineBoundaryPoint(s, moved[k], dir, other, &q)) return false;
            if (i == 0) out->fromAnchor = ShapeWorldToLocal(s, q);
            else        out->toAnchor   = ShapeWorldToLocal(s, q);
        } else {
            // Doblez: se desplaza con el tramo (sin salir de la hoja)
            Vector2 q = moved[k];
            if (q.x < 0.0f || q.y < 0.0f || q.x > page.x || q.y > page.y) return false;
            out->points[i - 1] = q;
        }
    }
    return true;
}
