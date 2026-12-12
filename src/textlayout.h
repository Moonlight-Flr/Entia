// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H

#include <stdbool.h>

#define TEXT_LAYOUT_MAX_LINES  32
#define TEXT_LINE_SPACING      1.2f    // altura de línea = tamaño de letra × 1,2

// Una línea del texto ya repartido: un trozo [start, start+length) del texto original
typedef struct {
    int   start;     // posición (en bytes) donde empieza la línea dentro del texto
    int   length;    // bytes de la línea (sin el espacio o salto donde se cortó)
    float width;     // ancho de la línea con la letra elegida
    float x, y;      // esquina superior izquierda (la rellena quien coloca el texto)
} TextLine;

typedef struct {
    TextLine lines[TEXT_LAYOUT_MAX_LINES];
    int      count;
    float    fontSize;
    float    lineHeight;
    bool     bold;
    bool     overflow;   // alguna palabra no cabe a lo ancho o hay demasiadas líneas
} TextLayout;

// Reparte el texto en líneas de como mucho 'maxWidth' de ancho, cortando por los espacios.
// Los saltos de línea '\n' fuerzan una línea nueva.
void  TextLayoutBuild(TextLayout *out, const char *text, float fontSize, bool bold, float maxWidth);

// Alto total del bloque de texto y ancho de la línea más larga
float TextLayoutHeight(const TextLayout *layout);
float TextLayoutWidth(const TextLayout *layout);

// Ancho de un trozo del texto (de 'start' a 'start + length', en bytes)
float TextMeasureRange(const char *text, int start, int length, float fontSize, bool bold);

#endif
