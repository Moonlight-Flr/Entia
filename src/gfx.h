#ifndef GFX_H
#define GFX_H

#include <stdbool.h>
#include "raylib.h"

// Primitivas de dibujo con coordenadas decimales (precisas a cualquier zoom)

// Línea discontinua: trazos de 'dash' unidades separados por huecos de 'gap'
void GfxDashedLine(Vector2 a, Vector2 b, float thick, float dash, float gap, Color color);

// Polígono convexo relleno y su contorno
void GfxFillPolygon(const Vector2 *points, int count, Color color);
void GfxStrokePolygon(const Vector2 *points, int count, float thick, Color color);

// Elipse rellena y su contorno (continuo o discontinuo)
void GfxFillEllipse(Vector2 center, float rx, float ry, Color color);
void GfxStrokeEllipse(Vector2 center, float rx, float ry, float thick, bool dashed, Color color);

#endif
