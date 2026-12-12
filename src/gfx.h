// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef GFX_H
#define GFX_H

#include <stdbool.h>
#include "raylib.h"

// Primitivas de dibujo del diagrama, con coordenadas decimales (precisas a cualquier zoom).
// Todo el diagrama se dibuja con ellas, así el mismo código sirve para la pantalla (y para
// exportar a PNG) y para exportar a PDF: basta con cambiar el destino

typedef struct PdfWriter PdfWriter;   // ver pdf.h

// Destino del dibujo: NULL = pantalla (raylib); si no, ese PDF
void GfxSetPdfTarget(PdfWriter *pdf);

// Línea recta y línea quebrada (los tramos se unen limpiamente)
void GfxLine(Vector2 a, Vector2 b, float thick, Color color);
void GfxPolyline(const Vector2 *points, int count, float thick, Color color);

// Rectángulo relleno y su contorno (el contorno queda por dentro, como en raylib)
void GfxFillRect(Rectangle r, Color color);
void GfxStrokeRect(Rectangle r, float thick, Color color);

// Texto del diagrama (letra Arimo en pantalla, Helvetica en PDF); (x, y) = esquina superior izquierda
void GfxText(const char *text, float x, float y, float size, bool bold, Color color);

// Línea discontinua: trazos de 'dash' unidades separados por huecos de 'gap'
void GfxDashedLine(Vector2 a, Vector2 b, float thick, float dash, float gap, Color color);

// Polígono convexo relleno y su contorno
void GfxFillPolygon(const Vector2 *points, int count, Color color);
void GfxStrokePolygon(const Vector2 *points, int count, float thick, Color color);

// Elipse rellena y su contorno (continuo o discontinuo)
void GfxFillEllipse(Vector2 center, float rx, float ry, Color color);
void GfxStrokeEllipse(Vector2 center, float rx, float ry, float thick, bool dashed, Color color);

#endif
