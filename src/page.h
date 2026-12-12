// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef PAGE_H
#define PAGE_H

#include "raylib.h"

// Tamaños de hoja disponibles (siempre en horizontal)
typedef enum { PAGE_A5, PAGE_A4, PAGE_A3 } PageSize;

// Tamaño de la hoja en unidades del lienzo.
// 1 unidad = 1 píxel con zoom al 100 % (a 96 ppp, como Word).
Vector2     PageGetSize(PageSize size);

// Conversión entre unidades del lienzo y milímetros (96 ppp: 1 mm = 96 / 25,4 unidades)
#define PAGE_UNITS_PER_MM (96.0f / 25.4f)
static inline float PageMmToUnits(float mm)    { return mm * PAGE_UNITS_PER_MM; }
static inline float PageUnitsToMm(float units) { return units / PAGE_UNITS_PER_MM; }

#endif
