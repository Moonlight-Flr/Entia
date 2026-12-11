#ifndef RIBBON_H
#define RIBBON_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "selection.h"
#include "textinput.h"
#include "page.h"

// Botones de las pestañas Archivo, Inicio, Opciones y Ayuda
typedef enum {
    RB_NONE = -1,
    RB_UNDO, RB_REDO,                         // Historial
    RB_PASTE, RB_CUT, RB_COPY, RB_DUPLICATE,  // Portapapeles
    RB_SELECT, RB_HAND,                       // Herramientas
    RB_DELETE,                                // Edición
    RB_FONT_MINUS, RB_FONT_FIELD, RB_FONT_PLUS, RB_FONT_ALL,   // Letra
    RB_WIDTH_FIELD, RB_HEIGHT_FIELD, RB_SAME_SIZE,             // Tamaño
    RB_UL_SOLID, RB_UL_DASHED,                // Subrayado
    RB_DOUBLE, RB_ARROW, RB_ORTHO,            // Conexión
    RB_GRID, RB_MAGNET, RB_SHRINK,            // Preferencias de edición
    RB_NEW, RB_OPEN, RB_SAVE, RB_SAVE_AS,     // Pestaña Archivo
    RB_EXPORT_PDF, RB_PNG_HD, RB_PNG_FULLHD, RB_PNG_2K,
    RB_PAGE_A5, RB_PAGE_A4, RB_PAGE_A3,       // Pestaña Opciones: hoja
    RB_ARROW_OPEN, RB_ARROW_CLOSED,           // punta de flecha
    RB_THEME_LIGHT, RB_THEME_DARK,            // aspecto de la interfaz
    RB_SHORTCUTS, RB_ABOUT,                   // Pestaña Ayuda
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
    int     docConns;      // conexiones que hay en el diagrama
    SelInfo info;          // resumen de lo seleccionado
    bool    grid;          // preferencias de edición activas
    bool    magnet;
    bool    shrinkText;
    PageSize page;         // hoja del diagrama
    bool    closedArrow;   // punta de flecha cerrada
    bool    dark;          // modo oscuro
    bool    helpOpen;      // panel de atajos abierto
} RibbonState;

// Botón pulsado en este fotograma (item = RB_NONE si ninguno).
// Para los campos, 'value' es lo escrito: RB_FONT_FIELD en puntos, RB_WIDTH_FIELD y
// RB_HEIGHT_FIELD en milímetros
typedef struct {
    RibbonItem item;
    float      value;
} RibbonAction;

// Pestañas del menú
#define RIBBON_TAB_FILE    0
#define RIBBON_TAB_HOME    1
#define RIBBON_TAB_OPTIONS 2
#define RIBBON_TAB_HELP    3

typedef struct {
    Rectangle  area;
    int        tab;               // pestaña cuyos botones se muestran
    Rectangle  rects[RB_COUNT];   // zona de cada botón
    float      separators[8];     // líneas verticales entre grupos (x)
    int        separatorCount;
    TextInput  input;             // campo en el que se está escribiendo (letra, ancho o alto)
    RibbonItem editing;           // cuál de ellos (RB_NONE si ninguno)
    RibbonItem hover;             // botón bajo el ratón
    double     hoverStart;        // desde cuándo (para mostrar la ayuda)
    RibbonItem held;              // botón − o + que se mantiene pulsado (se repite)
    double     nextRepeat;        // cuándo toca la siguiente repetición
} Ribbon;

void         RibbonInit(Ribbon *r);

// ¿Se está escribiendo en alguno de los campos de la barra?
bool         RibbonIsTyping(const Ribbon *r);

// Deja de escribir en el campo (sin aplicar nada)
void         RibbonCancelTyping(Ribbon *r);

// Procesa el ratón (y el campo si se está escribiendo en él) para los botones de la pestaña 'tab'
RibbonAction RibbonUpdate(Ribbon *r, Rectangle area, int tab, const RibbonState *state);

// Dibuja los botones de la pestaña (la de la última llamada a RibbonUpdate)
void         RibbonDraw(const Ribbon *r, const RibbonState *state);

// Dibuja la ayuda del botón bajo el ratón (llamar al final, para que quede encima de todo)
void         RibbonDrawTooltip(const Ribbon *r);

#endif
