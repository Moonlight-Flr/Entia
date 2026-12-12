// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stddef.h>
#include "gfx.h"
#include "pdf.h"
#include "fonts.h"

static PdfWriter *pdfTarget = NULL;   // NULL: se dibuja en pantalla

void GfxSetPdfTarget(PdfWriter *pdf) { pdfTarget = pdf; }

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

void GfxLine(Vector2 a, Vector2 b, float thick, Color color)
{
    if (pdfTarget != NULL) { Vector2 p[2] = { a, b }; PdfPolyline(pdfTarget, p, 2, false, thick, color); return; }
    DrawLineEx(a, b, thick, color);
}

void GfxPolyline(const Vector2 *points, int count, float thick, Color color)
{
    if (pdfTarget != NULL) { PdfPolyline(pdfTarget, points, count, false, thick, color); return; }
    for (int i = 0; i + 1 < count; i++) DrawLineEx(points[i], points[i + 1], thick, color);
}

void GfxFillRect(Rectangle r, Color color)
{
    if (pdfTarget != NULL) {
        Vector2 p[4] = { { r.x, r.y }, { r.x + r.width, r.y }, { r.x + r.width, r.y + r.height }, { r.x, r.y + r.height } };
        PdfFillPolygon(pdfTarget, p, 4, color);
        return;
    }
    DrawRectangleRec(r, color);
}

void GfxStrokeRect(Rectangle r, float thick, Color color)
{
    if (pdfTarget != NULL) {
        float h = thick / 2;   // el trazo va centrado en la línea: se mete medio grosor
        Vector2 p[4] = { { r.x + h, r.y + h }, { r.x + r.width - h, r.y + h },
                         { r.x + r.width - h, r.y + r.height - h }, { r.x + h, r.y + r.height - h } };
        PdfPolyline(pdfTarget, p, 4, true, thick, color);
        return;
    }
    DrawRectangleLinesEx(r, thick, color);
}

void GfxText(const char *text, float x, float y, float size, bool bold, Color color)
{
    if (pdfTarget != NULL) { PdfText(pdfTarget, text, x, y, size, bold, color); return; }
    DrawDocText(text, x, y, size, bold, color);
}

void GfxDashedLine(Vector2 a, Vector2 b, float thick, float dash, float gap, Color color)
{
    if (pdfTarget != NULL) { PdfDashedLine(pdfTarget, a, b, thick, dash, gap, color); return; }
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
    if (pdfTarget != NULL) { PdfFillPolygon(pdfTarget, points, count, color); return; }
    for (int i = 1; i < count - 1; i++)
        FillTriangle(points[0], points[i], points[i + 1], color);
}

void GfxStrokePolygon(const Vector2 *points, int count, float thick, Color color)
{
    if (pdfTarget != NULL) { PdfPolyline(pdfTarget, points, count, true, thick, color); return; }
    for (int i = 0; i < count; i++)
        DrawLineEx(points[i], points[(i + 1) % count], thick, color);
}

void GfxFillEllipse(Vector2 center, float rx, float ry, Color color)
{
    if (pdfTarget != NULL) { PdfFillEllipse(pdfTarget, center, rx, ry, color); return; }
    for (int i = 0; i < ELLIPSE_SEGMENTS; i++)
        FillTriangle(center, EllipsePoint(center, rx, ry, i),
                     EllipsePoint(center, rx, ry, i + 1), color);
}

void GfxStrokeEllipse(Vector2 center, float rx, float ry, float thick, bool dashed, Color color)
{
    if (pdfTarget != NULL) {
        if (!dashed) { PdfStrokeEllipse(pdfTarget, center, rx, ry, thick, color); return; }
        // Discontinua: los mismos trazos que en pantalla, cada uno con 4 puntos por segmento
        for (int i = 0; i < ELLIPSE_SEGMENTS; i++) {
            if ((i % 5) >= 3 || (i % 5) == 1 || (i % 5) == 2) continue;   // un trazo = segmentos 0..2
            Vector2 p[13];
            for (int k = 0; k <= 12; k++) {
                float t = 2.0f * PI_F * ((float)i + k / 4.0f) / ELLIPSE_SEGMENTS;
                p[k] = (Vector2){ center.x + rx * cosf(t), center.y + ry * sinf(t) };
            }
            PdfPolyline(pdfTarget, p, 13, false, thick, color);
        }
        return;
    }
    // Discontinua: se dibujan 3 segmentos y se saltan 2, alternando
    for (int i = 0; i < ELLIPSE_SEGMENTS; i++) {
        if (dashed && (i % 5) >= 3) continue;
        DrawLineEx(EllipsePoint(center, rx, ry, i), EllipsePoint(center, rx, ry, i + 1),
                   thick, color);
    }
}
