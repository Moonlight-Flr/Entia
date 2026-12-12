// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef PDF_H
#define PDF_H

#include <stdbool.h>
#include <stddef.h>
#include "raylib.h"

// Generador de PDF mínimo (una página, vectorial). Todo se dibuja en unidades de la hoja
// (las del lienzo: 96 por pulgada) y aquí se pasa a puntos de PDF (72 por pulgada).
// El texto usa Helvetica, una de las fuentes estándar que todo lector de PDF incluye
// (Arimo, la fuente del diagrama, tiene exactamente sus mismas medidas).

typedef struct PdfWriter {
    char  *data;       // contenido de la página (órdenes de dibujo de PDF)
    size_t length;
    size_t capacity;
    float  width;      // tamaño de la página en unidades de la hoja
    float  height;
    bool   failed;     // no hubo memoria en algún momento
} PdfWriter;

// Desde aquí, el punto (x, y) del diagrama (unidades del lienzo) queda en la esquina de arriba a la izquierda
// de la página (para exportar solo una zona). Llamar justo después de PdfBegin
void PdfSetOrigin(PdfWriter *pdf, float x, float y);

void PdfBegin(PdfWriter *pdf, float width, float height);
void PdfFree(PdfWriter *pdf);

// Escribe el archivo. Devuelve false si no se pudo
bool PdfSave(const PdfWriter *pdf, const char *path);

// ---------- Dibujo (coordenadas en unidades de la hoja, y hacia abajo como en pantalla) ----------

void PdfPolyline(PdfWriter *pdf, const Vector2 *points, int count, bool closed, float thick, Color color);
void PdfDashedLine(PdfWriter *pdf, Vector2 a, Vector2 b, float thick, float dash, float gap, Color color);
void PdfFillPolygon(PdfWriter *pdf, const Vector2 *points, int count, Color color);
void PdfFillEllipse(PdfWriter *pdf, Vector2 center, float rx, float ry, Color color);
void PdfStrokeEllipse(PdfWriter *pdf, Vector2 center, float rx, float ry, float thick, Color color);

// Texto en UTF-8; (x, y) es la esquina superior izquierda, como en pantalla
void PdfText(PdfWriter *pdf, const char *text, float x, float y, float size, bool bold, Color color);

#endif
