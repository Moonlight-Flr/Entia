// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef FONTS_H
#define FONTS_H

#include <stdbool.h>
#include "raylib.h"

// Carga las fuentes incrustadas. Llamar una vez, después de InitWindow()
void  FontsLoad(void);

// Libera las fuentes. Llamar antes de CloseWindow()
void  FontsUnload(void);

// ---------- Interfaz (Inter): nítida a cada tamaño en píxeles ----------
void  DrawUiText(const char *text, float x, float y, int size, Color color);
float MeasureUiText(const char *text, int size);

// ---------- Diagrama (Arimo, mismas medidas que Helvetica): se escala con el zoom ----------
void  DrawDocText(const char *text, float x, float y, float size, bool bold, Color color);
float MeasureDocText(const char *text, float size, bool bold);

#endif
