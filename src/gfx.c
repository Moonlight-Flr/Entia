#include <math.h>
#include "gfx.h"

#define ELLIPSE_SEGMENTS 64
#define PI_F 3.14159265358979f

// raylib solo pinta triángulos en un sentido de giro concreto: se corrige si hace falta
static void FillTriangle(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0.0f) DrawTriangle(a, c, b, color);
    else              DrawTriangle(a, b, c, color);
}

static Vector2 EllipsePoint(Vector2 c, float rx, float ry, int i)
{
    float t = 2.0f * PI_F * (float)i / ELLIPSE_SEGMENTS;
    return (Vector2){ c.x + rx * cosf(t), c.y + ry * sinf(t) };
}

void GfxDashedLine(Vector2 a, Vector2 b, float thick, float dash, float gap, Color color)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    float length = sqrtf(dx * dx + dy * dy);
    if (length <= 0.0f) return;

    float ux = dx / length, uy = dy / length;
    for (float d = 0.0f; d < length; d += dash + gap) {
        float end = (d + dash < length) ? d + dash : length;
        DrawLineEx((Vector2){ a.x + ux * d,   a.y + uy * d },
                   (Vector2){ a.x + ux * end, a.y + uy * end }, thick, color);
    }
}

void GfxFillPolygon(const Vector2 *points, int count, Color color)
{
    for (int i = 1; i < count - 1; i++)
        FillTriangle(points[0], points[i], points[i + 1], color);
}

void GfxStrokePolygon(const Vector2 *points, int count, float thick, Color color)
{
    for (int i = 0; i < count; i++)
        DrawLineEx(points[i], points[(i + 1) % count], thick, color);
}

void GfxFillEllipse(Vector2 center, float rx, float ry, Color color)
{
    for (int i = 0; i < ELLIPSE_SEGMENTS; i++)
        FillTriangle(center, EllipsePoint(center, rx, ry, i),
                     EllipsePoint(center, rx, ry, i + 1), color);
}

void GfxStrokeEllipse(Vector2 center, float rx, float ry, float thick, bool dashed, Color color)
{
    // Discontinua: se dibujan 3 segmentos y se saltan 2, alternando
    for (int i = 0; i < ELLIPSE_SEGMENTS; i++) {
        if (dashed && (i % 5) >= 3) continue;
        DrawLineEx(EllipsePoint(center, rx, ry, i), EllipsePoint(center, rx, ry, i + 1),
                   thick, color);
    }
}
