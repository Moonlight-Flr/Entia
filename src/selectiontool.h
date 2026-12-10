#ifndef SELECTIONTOOL_H
#define SELECTIONTOOL_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "document.h"
#include "selection.h"

// Herramienta cursor sobre el lienzo: seleccionar, mover, redimensionar y rotar
typedef enum {
    SELECT_IDLE,       // sin hacer nada
    SELECT_PENDING,    // pulsado sobre un símbolo: aún no se sabe si es clic o arrastre
    SELECT_MOVING,     // arrastrando los símbolos seleccionados
    SELECT_MARQUEE,    // dibujando un recuadro de selección
    SELECT_RESIZING,   // arrastrando un punto de redimensionado
    SELECT_ROTATING,   // arrastrando el punto de rotación (triángulo ES)
    SELECT_BEND_PENDING, // pulsado sobre una conexión: si se arrastra, se crea un doblez
    SELECT_BENDING,    // arrastrando un punto de doblez de una conexión
    SELECT_ENDPOINT,   // arrastrando un extremo de una conexión por el contorno del símbolo
    SELECT_LABEL_PENDING, // pulsado sobre una etiqueta: si se arrastra, se mueve
    SELECT_LABEL,      // arrastrando la etiqueta de una conexión
    SELECT_SEGMENT_PENDING, // pulsado sobre la línea seleccionada: si se arrastra, se mueve el tramo
    SELECT_SEGMENT     // moviendo un tramo de la conexión en paralelo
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
    int        handle;               // punto que se arrastra al redimensionar (0..7)
    Rectangle  startBounds;          // caja del símbolo al empezar a redimensionar
    int        bendIndex;            // doblez que se arrastra (o donde se insertará uno nuevo)
    int        lastBendIndex;        // último doblez pulsado (para el doble clic que lo quita)
    double     lastBendTime;
    int        endIndex;             // extremo que se arrastra (CONN_END_FROM / CONN_END_TO)
    int        lastEndIndex;         // último extremo pulsado (para el doble clic que lo suelta)
    double     lastEndTime;
    Vector2    labelGrab;            // del ratón al centro de la etiqueta al pulsarla
    bool       magnet;               // imán activado (guías, ángulos rectos). Alt lo anula al arrastrar
    bool       guideOn[2];           // guías visibles al mover: [0] vertical, [1] horizontal
    Vector2    guide[2][2];          // extremos de cada guía
    int        segIndex;             // tramo que se mueve en paralelo
    int        segCount;             // puntos del recorrido al empezar a moverlo
    Vector2    segPath[CONN_PATH_MAX];
    Connection segBase;              // la conexión al empezar (materializada)
} SelectionTool;

void SelectionToolInit(SelectionTool *t);

// ¿Se está moviendo, redimensionando o rotando algo ahora mismo?
bool SelectionToolIsBusy(const SelectionTool *t);

// Cursor del ratón adecuado (flechas de redimensionar, mover...) o -1 si no aplica
int  SelectionToolCursor(const SelectionTool *t, const Selection *sel, const Document *doc,
                         Rectangle canvas, const CanvasView *view);

// ¿El ratón está sobre un punto de la selección (redimensionar, rotar, doblez o extremo)?
// Entonces el clic es para la herramienta, no para empezar a escribir en el símbolo
bool SelectionToolOverHandle(const Selection *sel, const Document *doc,
                             Rectangle canvas, const CanvasView *view);

// Procesa el ratón sobre el lienzo
void SelectionToolUpdate(SelectionTool *t, Selection *sel, Document *doc,
                         Rectangle canvas, const CanvasView *view);

// Dibuja el marco de los seleccionados, sus puntos y el recuadro de selección
void SelectionToolDraw(const SelectionTool *t, const Selection *sel, const Document *doc,
                       Rectangle canvas, const CanvasView *view);

#endif
