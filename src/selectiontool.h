#ifndef SELECTIONTOOL_H
#define SELECTIONTOOL_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "document.h"
#include "selection.h"

// Herramienta cursor sobre el lienzo: seleccionar, mover y seleccionar con recuadro
typedef enum {
    SELECT_IDLE,       // sin hacer nada
    SELECT_PENDING,    // pulsado sobre un símbolo: aún no se sabe si es clic o arrastre
    SELECT_MOVING,     // arrastrando los símbolos seleccionados
    SELECT_MARQUEE     // dibujando un recuadro de selección
} SelectMode;

typedef struct {
    SelectMode mode;
    Vector2    pressScreen;          // dónde se pulsó (pantalla)
    Vector2    pressWorld;           // dónde se pulsó (lienzo)
    int        pressedId;            // símbolo pulsado (-1 = ninguno)
    bool       pressedWasSelected;   // ¿ya estaba seleccionado antes de pulsar?
    bool       additive;             // se pulsó con Shift o Ctrl
    Rectangle  groupStart;           // caja de la selección al empezar a mover
    Vector2    applied;              // desplazamiento ya aplicado durante el arrastre
} SelectionTool;

void SelectionToolInit(SelectionTool *t);

// ¿Se están moviendo símbolos ahora mismo?
bool SelectionToolIsMoving(const SelectionTool *t);

// Procesa el ratón sobre el lienzo
void SelectionToolUpdate(SelectionTool *t, Selection *sel, Document *doc,
                         Rectangle canvas, const CanvasView *view);

// Dibuja el marco de los seleccionados y el recuadro de selección
void SelectionToolDraw(const SelectionTool *t, const Selection *sel, const Document *doc,
                       Rectangle canvas, const CanvasView *view);

#endif
