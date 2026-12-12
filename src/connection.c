// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <string.h>
#include "connection.h"
#include "gfx.h"
#include "settings.h"

#define ARROW_LENGTH 11.0f    // largo de la punta de flecha
#define ARROW_HALF    5.5f    // medio ancho de la punta de flecha

static const char *KIND_NAMES[CONN_KIND_COUNT] = { "Línea", "Línea doble", "Flecha" };

const char *ConnKindName(ConnKind kind) { return KIND_NAMES[kind]; }

void ConnectionInit(Connection *c, int id, int fromId, int toId, ConnKind kind)
{
    memset(c, 0, sizeof *c);
    c->id         = id;
    c->fromId     = fromId;
    c->toId       = toId;
    c->doubleLine = (kind == CONN_KIND_DOUBLE);
    c->arrow      = (kind == CONN_KIND_ARROW);
    c->labelSize  = CONN_LABEL_FONT;
}

// ---------- Puntos de doblez ----------

bool ConnectionInsertPoint(Connection *c, int index, Vector2 p)
{
    if (c->pointCount >= CONN_MAX_POINTS) return false;
    if (index < 0) index = 0;
    if (index > c->pointCount) index = c->pointCount;
    memmove(&c->points[index + 1], &c->points[index], (size_t)(c->pointCount - index) * sizeof c->points[0]);
    c->points[index] = p;
    c->pointCount++;
    return true;
}

void ConnectionRemovePoint(Connection *c, int index)
{
    if (index < 0 || index >= c->pointCount) return;
    memmove(&c->points[index], &c->points[index + 1], (size_t)(c->pointCount - index - 1) * sizeof c->points[0]);
    c->pointCount--;
}

// ---------- Geometría ----------

static float Length(Vector2 v) { return sqrtf(v.x * v.x + v.y * v.y); }

static float SegmentDistance(Vector2 a, Vector2 b, Vector2 p)
{
    Vector2 ab = { b.x - a.x, b.y - a.y };
    float   len2 = ab.x * ab.x + ab.y * ab.y;
    float   t = (len2 > 0.0f) ? ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / len2 : 0.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    Vector2 closest = { a.x + ab.x * t, a.y + ab.y * t };
    return Length((Vector2){ p.x - closest.x, p.y - closest.y });
}

float PathDistance(const Vector2 *points, int count, Vector2 p)
{
    float best = 1e9f;
    for (int i = 0; i + 1 < count; i++) {
        float d = SegmentDistance(points[i], points[i + 1], p);
        if (d < best) best = d;
    }
    return best;
}

// ---------- Dibujo ----------

void ConnectionDrawLines(const Vector2 *points, int count, float lineWidth, Color color)
{
    GfxPolyline(points, count, lineWidth, color);
}

void ConnectionDrawArrowHead(Vector2 prev, Vector2 tip, float lineWidth, Color color)
{
    Vector2 dir = { tip.x - prev.x, tip.y - prev.y };
    float   len = Length(dir);
    if (len <= 0.0f) return;

    Vector2 u    = { dir.x / len, dir.y / len };        // dirección de la línea
    Vector2 n    = { -u.y, u.x };                       // perpendicular
    Vector2 base = { tip.x - u.x * ARROW_LENGTH, tip.y - u.y * ARROW_LENGTH };

    Vector2 v[3] = { { base.x + n.x * ARROW_HALF, base.y + n.y * ARROW_HALF }, tip,
                     { base.x - n.x * ARROW_HALF, base.y - n.y * ARROW_HALF } };
    if (SettingsGet()->closedArrow) {
        // Cerrada: triángulo relleno (con su contorno, para que tenga el mismo grosor de línea)
        GfxFillPolygon(v, 3, color);
        GfxStrokePolygon(v, 3, lineWidth, color);
    } else {
        // Abierta: dos trazos desde la punta hacia atrás, uno a cada lado
        GfxPolyline(v, 3, lineWidth, color);
    }
}

// Corte de los segmentos a-b y c-d: parámetro 't' a lo largo de a-b (false si no se cortan)
static bool SegmentIntersect(Vector2 a, Vector2 b, Vector2 c, Vector2 d, float *t)
{
    float rx = b.x - a.x, ry = b.y - a.y, sx = d.x - c.x, sy = d.y - c.y;
    float den = rx * sy - ry * sx;
    if (den > -1e-6f && den < 1e-6f) return false;        // paralelos
    float qx = c.x - a.x, qy = c.y - a.y;
    float tt = (qx * sy - qy * sx) / den;                 // a lo largo de a-b
    float uu = (qx * ry - qy * rx) / den;                 // a lo largo de c-d
    if (tt < 0.0f || tt > 1.0f || uu < 0.0f || uu > 1.0f) return false;
    *t = tt;
    return true;
}

void ConnectionClipToArrow(Vector2 prev, Vector2 tip, Vector2 *side, int count)
{
    if (count < 2) return;
    Vector2 dir = { tip.x - prev.x, tip.y - prev.y };
    float   len = Length(dir);
    if (len <= 0.0f) return;

    Vector2 u    = { dir.x / len, dir.y / len };
    Vector2 n    = { -u.y, u.x };
    Vector2 base = { tip.x - u.x * ARROW_LENGTH, tip.y - u.y * ARROW_LENGTH };
    Vector2 wing[2] = { { base.x + n.x * ARROW_HALF, base.y + n.y * ARROW_HALF },
                        { base.x - n.x * ARROW_HALF, base.y - n.y * ARROW_HALF } };

    // El último tramo de la línea se corta con el lado de la punta que encuentre primero
    Vector2 a = side[count - 2], b = side[count - 1];
    float   best = 2.0f, t;
    for (int k = 0; k < 2; k++)
        if (SegmentIntersect(a, b, tip, wing[k], &t) && t < best) best = t;
    if (best <= 1.0f) side[count - 1] = (Vector2){ a.x + (b.x - a.x) * best, a.y + (b.y - a.y) * best };
}

void ConnectionDrawPath(const Vector2 *points, int count, bool doubleLine, bool arrow,
                        float lineWidth, Color color)
{
    if (count < 2) return;

    for (int i = 0; i + 1 < count; i++) {
        Vector2 a = points[i], b = points[i + 1];
        if (!doubleLine) {
            DrawLineEx(a, b, lineWidth, color);
            continue;
        }
        float len = Length((Vector2){ b.x - a.x, b.y - a.y });
        if (len <= 0.0f) continue;
        Vector2 n = { -(b.y - a.y) / len * CONN_DOUBLE_GAP, (b.x - a.x) / len * CONN_DOUBLE_GAP };
        DrawLineEx((Vector2){ a.x + n.x, a.y + n.y }, (Vector2){ b.x + n.x, b.y + n.y }, lineWidth, color);
        DrawLineEx((Vector2){ a.x - n.x, a.y - n.y }, (Vector2){ b.x - n.x, b.y - n.y }, lineWidth, color);
    }

    if (arrow) ConnectionDrawArrowHead(points[count - 2], points[count - 1], lineWidth, color);
}

void ConnKindDrawIcon(ConnKind kind, Rectangle r, Color color)
{
    Vector2 path[2] = {
        { r.x + 4,           r.y + r.height / 2 },
        { r.x + r.width - 4, r.y + r.height / 2 },
    };
    ConnectionDrawPath(path, 2, kind == CONN_KIND_DOUBLE, kind == CONN_KIND_ARROW, 1.2f, color);
}
