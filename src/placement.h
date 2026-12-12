// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef PLACEMENT_H
#define PLACEMENT_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "document.h"

// Colocación de símbolos nuevos desde el panel:
//   - Clic en un símbolo del panel y después clic en la hoja, o
//   - Arrastrar un símbolo del panel y soltarlo sobre la hoja
typedef struct {
    int     armedIndex;     // símbolo elegido con un clic (-1 = ninguno)
    int     pressedIndex;   // fila del panel pulsada ahora mismo (-1 = ninguna)
    Vector2 pressPos;       // dónde se pulsó (para distinguir clic de arrastre)
    bool    dragging;       // se está arrastrando un símbolo desde el panel
} Placement;

void PlacementInit(Placement *p);
void PlacementCancel(Placement *p);


// ¿Se está colocando algo (elegido o arrastrando)?
bool PlacementIsActive(const Placement *p);

// Fila del panel que debe verse resaltada (-1 = ninguna)
int  PlacementHighlightIndex(const Placement *p);

// Nombre del símbolo que se está colocando (o NULL)
const char *PlacementTypeName(const Placement *p);

// Procesa el ratón. Devuelve true si se ha añadido un símbolo al documento
bool PlacementUpdate(Placement *p, Rectangle panel, Rectangle canvas,
                     const CanvasView *view, Document *doc);

// Dibuja la vista previa semitransparente del símbolo bajo el cursor
void PlacementDrawPreview(const Placement *p, Rectangle canvas,
                          const CanvasView *view, const Document *doc);

#endif
