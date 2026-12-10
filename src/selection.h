#ifndef SELECTION_H
#define SELECTION_H

#include <stdbool.h>
#include "raylib.h"
#include "document.h"

// Símbolos y conexiones seleccionados, guardados por su identificador
// (así la selección sigue siendo válida aunque cambie el orden de la lista)
typedef struct {
    int *ids;
    int  count;
    int  capacity;
} Selection;

void SelInit(Selection *sel);
void SelFree(Selection *sel);

void SelClear(Selection *sel);
bool SelContains(const Selection *sel, int id);
void SelAdd(Selection *sel, int id);          // no añade duplicados
void SelRemove(Selection *sel, int id);
void SelToggle(Selection *sel, int id);       // añade si no está, quita si está
void SelSetSingle(Selection *sel, int id);    // deja seleccionado solo ese
void SelSelectAll(Selection *sel, const Document *doc);

// Quita de la selección los identificadores que ya no existen en el documento
void SelPrune(Selection *sel, const Document *doc);

// Caja que engloba todos los seleccionados. Devuelve false si no hay ninguno
bool SelBounds(const Selection *sel, const Document *doc, Rectangle *out);

// Desplaza todos los símbolos seleccionados. Los puntos de doblez de las conexiones
// cuyos dos extremos se mueven también se desplazan (así la forma de la línea se conserva)
void SelMove(const Selection *sel, Document *doc, Vector2 delta);

// Activa o desactiva el modo ortogonal en las conexiones seleccionadas.
// Devuelve false si no había ninguna conexión seleccionada
bool SelToggleOrthogonal(const Selection *sel, Document *doc);

// Borra del documento todos los seleccionados (símbolos y conexiones) y vacía la selección
void SelDelete(Selection *sel, Document *doc);

// ---------- Propiedades de lo seleccionado (para la barra de botones) ----------

// Estado de una propiedad sí/no en varios elementos
typedef enum { TRI_NONE = -2, TRI_MIXED = -1, TRI_OFF = 0, TRI_ON = 1 } TriState;

typedef struct {
    int      shapes;          // símbolos seleccionados
    int      conns;           // conexiones seleccionadas
    float    fontSize;        // tamaño de letra común (0 = distintos o ninguno)
    int      attributes;      // atributos seleccionados (los únicos que se subrayan)
    int      underline;       // subrayado común de esos atributos (-1 = distintos)
    TriState doubleLine;      // de las conexiones seleccionadas
    TriState arrow;
    TriState orthogonal;
} SelInfo;

// Resume lo seleccionado. Si no hay nada seleccionado, el tamaño de letra es el común
// a todos los símbolos del diagrama (la barra lo aplica entonces a todos)
void SelGetInfo(const Selection *sel, const Document *doc, SelInfo *out);

// ¿El símbolo es un atributo (los únicos que llevan subrayado)?
bool ShapeTypeIsAttribute(ShapeType type);

// Tamaño de letra de los símbolos seleccionados (o de todos, si no hay selección).
// 'delta' != 0: suma ese valor a cada uno; si no, pone 'size'. Los símbolos crecen si hace falta
void SelSetFontSize(const Selection *sel, Document *doc, float size, float delta);

// Tamaño de letra de todos los símbolos del diagrama
void DocSetAllFontSize(Document *doc, float size);

// Subrayado de los atributos seleccionados: si todos lo tienen ya, se quita; si no, se pone
void SelToggleUnderline(const Selection *sel, Document *doc, Underline kind);

// Línea doble o flecha en las conexiones seleccionadas (igual que el modo ortogonal)
void SelToggleDoubleLine(const Selection *sel, Document *doc);
void SelToggleArrow(const Selection *sel, Document *doc);

#endif
