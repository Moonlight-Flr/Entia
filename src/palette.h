#ifndef PALETTE_H
#define PALETTE_H

#include "raylib.h"
#include "shape.h"

// Panel izquierdo: lista de símbolos que se pueden añadir al diagrama

int       PaletteItemCount(void);
ShapeType PaletteItemType(int index);

// Rectángulo de la fila 'index' dentro del panel
Rectangle PaletteItemRect(Rectangle panel, int index);

// Fila bajo el punto indicado, o -1 si no hay ninguna
int       PaletteHitTest(Rectangle panel, Vector2 point);

// Dibuja las filas. 'activeIndex' se resalta (símbolo elegido para colocar), o -1
void      PaletteDraw(Rectangle panel, int activeIndex);

#endif
