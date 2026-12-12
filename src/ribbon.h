// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef RIBBON_H
#define RIBBON_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "selection.h"
#include "textinput.h"
#include "page.h"

#define RIBBON_EXT_MAX        8   // interruptores de extensiones como mucho
#define RIBBON_EXTNUM_MAX     4   // ajustes numéricos de extensiones como mucho
#define RIBBON_EXTCHOICE_MAX  4   // desplegables de extensiones como mucho
#define RIBBON_EXTGROUP_MAX   8   // extensiones (un grupo cada una)
#define RIBBON_CHOICE_OPTIONS_MAX 8

// Botones de las pestañas Archivo, Inicio, Opciones, Ayuda y Extensiones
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
    RB_COPY_IMAGE, RB_CROP_EXPORT,            // copiar como imagen · exportar solo el diagrama
    RB_RECENT,                                // lista de diagramas recientes
    RB_CONN_RESET,                            // restablecer las conexiones seleccionadas
    RB_UI_MINUS, RB_UI_PLUS, RB_UI_AUTO,      // Opciones: tamaño de la interfaz
    RB_ALIGN_LEFT, RB_ALIGN_CENTER, RB_ALIGN_RIGHT,     // Inicio: alinear...
    RB_ALIGN_TOP, RB_ALIGN_MIDDLE, RB_ALIGN_BOTTOM,
    RB_DISTRIBUTE_H, RB_DISTRIBUTE_V,                   // ...y repartir
    RB_PAGE_A5, RB_PAGE_A4, RB_PAGE_A3,       // Pestaña Opciones: hoja
    RB_ARROW_OPEN, RB_ARROW_CLOSED,           // punta de flecha
    RB_THEME_LIGHT, RB_THEME_DARK,            // aspecto de la interfaz
    RB_SHORTCUTS, RB_ABOUT,                   // Pestaña Ayuda
    RB_EXT_0, RB_EXT_1, RB_EXT_2, RB_EXT_3,   // interruptores de las extensiones (Extensiones)
    RB_EXT_4, RB_EXT_5, RB_EXT_6, RB_EXT_7,
    RB_EXTNUM_MINUS_0, RB_EXTNUM_PLUS_0,      // ajustes numéricos de las extensiones
    RB_EXTNUM_MINUS_1, RB_EXTNUM_PLUS_1,
    RB_EXTNUM_MINUS_2, RB_EXTNUM_PLUS_2,
    RB_EXTNUM_MINUS_3, RB_EXTNUM_PLUS_3,
    RB_EXTCHOICE_0, RB_EXTCHOICE_1,           // desplegables de las extensiones
    RB_EXTCHOICE_2, RB_EXTCHOICE_3,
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
    bool    cropExport;    // exportar "solo el diagrama"
    bool    closedArrow;   // punta de flecha cerrada
    bool    dark;          // modo oscuro
    bool    helpOpen;      // panel de atajos abierto
    int     recentCount;   // diagramas en la lista de recientes
    char    uiSizeText[24];   // tamaño de la interfaz ("125%")
    bool    uiCanDown;
    bool    uiCanUp;
    bool    uiAuto;           // el de Windows
    bool    extOn[RIBBON_EXT_MAX];   // estado de los interruptores de las extensiones
    bool    extToggleEnabled[RIBBON_EXT_MAX];          // (los no disponibles, en gris)
    bool    extNumEnabled[RIBBON_EXTNUM_MAX];
    bool    extChoiceEnabled[RIBBON_EXTCHOICE_MAX];
    char    extNumText[RIBBON_EXTNUM_MAX][16];   // valor de sus ajustes numéricos ("50%")
    bool    extNumCanDown[RIBBON_EXTNUM_MAX];
    bool    extNumCanUp[RIBBON_EXTNUM_MAX];
    char    extChoiceText[RIBBON_EXTCHOICE_MAX][48];   // opción elegida en sus desplegables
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
#define RIBBON_TAB_EXT     4   // solo si hay alguna extensión

typedef struct {
    Rectangle   area;
    const char *extLabels[RIBBON_EXT_MAX];     // interruptores de las extensiones
    const char *extTooltips[RIBBON_EXT_MAX];
    int         extCount;
    const char *extNumLabels[RIBBON_EXTNUM_MAX];   // ajustes numéricos de las extensiones
    const char *extNumTooltips[RIBBON_EXTNUM_MAX];
    int         extNumCount;
    Rectangle   extNumValue[RIBBON_EXTNUM_MAX];    // dónde va el valor (entre − y +)
    Rectangle   extNumLabel[RIBBON_EXTNUM_MAX];    // y su nombre (encima)
    const char *extChoiceLabels[RIBBON_EXTCHOICE_MAX];   // desplegables de las extensiones
    const char *extChoiceTooltips[RIBBON_EXTCHOICE_MAX];
    int         extChoiceCount;
    Rectangle   extChoiceLabel[RIBBON_EXTCHOICE_MAX];    // su nombre (encima)
    const char *extChoiceOptions[RIBBON_EXTCHOICE_MAX][RIBBON_CHOICE_OPTIONS_MAX];   // (para su ancho)
    int         extChoiceOptionCount[RIBBON_EXTCHOICE_MAX];
    const char *extGroupNames[RIBBON_EXTGROUP_MAX];      // una extensión por grupo: su nombre...
    int         extGroupToggles[RIBBON_EXTGROUP_MAX];    // ...y cuántos controles de cada clase
    int         extGroupNumbers[RIBBON_EXTGROUP_MAX];
    int         extGroupChoices[RIBBON_EXTGROUP_MAX];
    int         extGroupCount;
    Rectangle   extGroupName[RIBBON_EXTGROUP_MAX];       // dónde va el nombre
    Rectangle   uiSizeValue;                       // tamaño de la interfaz: el valor...
    Rectangle   uiSizeLabel;                       // ...y su nombre
    float       scrollX;        // desplazamiento si los botones no caben a lo ancho
    float       contentWidth;   // ancho que ocupan todos los botones de la pestaña
    int        tab;               // pestaña cuyos botones se muestran
    Rectangle  rects[RB_COUNT];   // zona de cada botón
    float      separators[16];    // líneas verticales entre grupos (x)
    int        separatorCount;
    TextInput  input;             // campo en el que se está escribiendo (letra, ancho o alto)
    RibbonItem editing;           // cuál de ellos (RB_NONE si ninguno)
    RibbonItem hover;             // botón bajo el ratón
    double     hoverStart;        // desde cuándo (para mostrar la ayuda)
    RibbonItem held;              // botón − o + que se mantiene pulsado (se repite)
    double     nextRepeat;        // cuándo toca la siguiente repetición
} Ribbon;

void         RibbonInit(Ribbon *r);

// Controles que añaden las extensiones (salen en la pestaña Extensiones, un grupo por cada una,
// en el orden de las listas). Los textos deben seguir existiendo mientras se use la barra
void         RibbonSetExtensionToggles(Ribbon *r, const char *const *labels, const char *const *tooltips, int count);
void         RibbonSetExtensionNumbers(Ribbon *r, const char *const *labels, const char *const *tooltips, int count);
void         RibbonSetExtensionChoices(Ribbon *r, const char *const *labels, const char *const *tooltips, int count);
void         RibbonSetExtensionChoiceOptions(Ribbon *r, int index, const char *const *options, int count);
void         RibbonSetExtensionGroups(Ribbon *r, const char *const *names, const int *toggles,
                                      const int *numbers, const int *choices, int count);

// ¿Se está escribiendo en alguno de los campos de la barra?
bool         RibbonIsTyping(const Ribbon *r);


// Procesa el ratón (y el campo si se está escribiendo en él) para los botones de la pestaña 'tab'
RibbonAction RibbonUpdate(Ribbon *r, Rectangle area, int tab, const RibbonState *state);

// Dibuja los botones de la pestaña (la de la última llamada a RibbonUpdate)
void         RibbonDraw(const Ribbon *r, const RibbonState *state);

// Caja de un desplegable (la usa también la lista desplegada)
void         RibbonDrawChoiceBox(Rectangle box, const char *text, bool enabled, bool hovered, bool open);

// Dibuja la ayuda del botón bajo el ratón (llamar al final, para que quede encima de todo)
void         RibbonDrawTooltip(const Ribbon *r);

#endif
