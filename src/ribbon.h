#ifndef RIBBON_H
#define RIBBON_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "selection.h"
#include "textinput.h"

// Botones de la pestaña Inicio
typedef enum {
    RB_NONE = -1,
    RB_UNDO, RB_REDO,                         // Historial
    RB_PASTE, RB_CUT, RB_COPY, RB_DUPLICATE,  // Portapapeles
    RB_SELECT, RB_HAND,                       // Herramientas
    RB_DELETE,                                // Edición
    RB_FONT_MINUS, RB_FONT_FIELD, RB_FONT_PLUS, RB_FONT_ALL,   // Letra
    RB_UL_SOLID, RB_UL_DASHED,                // Subrayado
    RB_DOUBLE, RB_ARROW, RB_ORTHO,            // Conexión
    RB_COUNT
} RibbonItem;

// Lo que la barra necesita saber para mostrar cada botón activo, desactivado o pulsado
typedef struct {
    bool    canUndo;
    bool    canRedo;
    Tool    tool;
    bool    hasSelection;
    bool    canPaste;      // hay algo en el portapapeles de Entia
    int     docShapes;     // símbolos que hay en el diagrama
    SelInfo info;          // resumen de lo seleccionado
} RibbonState;

// Botón pulsado en este fotograma (item = RB_NONE si ninguno).
// Para RB_FONT_FIELD, 'value' es el tamaño escrito
typedef struct {
    RibbonItem item;
    float      value;
} RibbonAction;

typedef struct {
    Rectangle  area;
    Rectangle  rects[RB_COUNT];   // zona de cada botón
    float      separators[8];     // líneas verticales entre grupos (x)
    int        separatorCount;
    TextInput  fontInput;         // campo del tamaño de letra
    RibbonItem hover;             // botón bajo el ratón
    double     hoverStart;        // desde cuándo (para mostrar la ayuda)
    RibbonItem held;              // botón − o + que se mantiene pulsado (se repite)
    double     nextRepeat;        // cuándo toca la siguiente repetición
} Ribbon;

void         RibbonInit(Ribbon *r);

// Procesa el ratón (y el campo de letra si se está escribiendo en él)
RibbonAction RibbonUpdate(Ribbon *r, Rectangle area, const RibbonState *state);

// Dibuja los botones dentro de la zona de la barra
void         RibbonDraw(const Ribbon *r, const RibbonState *state);

// Dibuja la ayuda del botón bajo el ratón (llamar al final, para que quede encima de todo)
void         RibbonDrawTooltip(const Ribbon *r);

#endif
