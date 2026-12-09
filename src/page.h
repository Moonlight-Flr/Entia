#ifndef PAGE_H
#define PAGE_H

#include "raylib.h"

// Tamaños de hoja disponibles (siempre en horizontal)
typedef enum { PAGE_A5, PAGE_A4, PAGE_A3 } PageSize;

// Tamaño de la hoja en unidades del lienzo.
// 1 unidad = 1 píxel con zoom al 100 % (a 96 ppp, como Word).
Vector2     PageGetSize(PageSize size);
const char *PageGetName(PageSize size);

#endif
