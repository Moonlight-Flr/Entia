// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef PALETTE_H
#define PALETTE_H

#include <stdbool.h>
#include "raylib.h"
#include "shape.h"
#include "connection.h"

// Panel izquierdo: símbolos (figuras) y tipos de conexión que se pueden añadir al diagrama.
// Si no cabe todo, se desplaza con la rueda del ratón o el touchpad.


// ¿La fila es una figura? (si no, es un tipo de conexión)
bool      PaletteItemIsShape(int index);
ShapeType PaletteItemType(int index);   // solo para filas de figura
ConnKind  PaletteItemConn(int index);   // solo para filas de conexión


// Fila visible bajo el punto indicado, o -1 si no hay ninguna
int       PaletteHitTest(Rectangle panel, Vector2 point);

// Desplazamiento del panel con la rueda (llamar en cada fotograma)
void      PaletteUpdate(Rectangle panel);

// Dibuja las filas. 'activeIndex' se resalta (lo elegido para colocar o conectar), o -1
void      PaletteDraw(Rectangle panel, int activeIndex);

// Qué representa el símbolo bajo el ratón (tras un momento quieto encima). Encima de todo
void      PaletteDrawTooltip(Rectangle panel);

#endif
