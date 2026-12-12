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

// Mover lo seleccionado con las flechas: como SelMove, pero sin salirse de la hoja (si ya
// toca el borde, no se mueve más). Devuelve false si no hay símbolos seleccionados o no se movió
bool SelNudge(const Selection *sel, Document *doc, Vector2 delta);

// Restablecer las conexiones seleccionadas: sin dobleces, con los extremos y la etiqueta
// otra vez automáticos (se conservan el tipo, la etiqueta y si es ortogonal). false si no hay
bool SelResetConnections(const Selection *sel, Document *doc);

// Caja de todo el diagrama (símbolos, dobleces y etiquetas). false si está vacío
bool DocContentBounds(const Document *doc, Rectangle *out);

// Alinear los símbolos seleccionados (2 o más) con la caja que los engloba a todos: sus bordes
// izquierdos, sus centros, sus bordes derechos... (cuenta lo que se ve: un símbolo girado,
// por su caja girada). Las conexiones se adaptan solas. false si hay menos de 2
typedef enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT, ALIGN_TOP, ALIGN_MIDDLE, ALIGN_BOTTOM } AlignMode;
bool SelAlign(const Selection *sel, Document *doc, AlignMode mode);

// Repartir los símbolos seleccionados (3 o más) para que quede la misma separación entre
// cada uno y el siguiente, en horizontal o en vertical. Los de los extremos no se mueven.
// false si hay menos de 3
bool SelDistribute(const Selection *sel, Document *doc, bool horizontal);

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
    float    fontSize;        // tamaño de letra común de símbolos y etiquetas (0 = distintos o ninguno)
    float    width;           // ancho común de los símbolos seleccionados (0 = distintos o ninguno)
    float    height;          // alto común (0 = distintos o ninguno)
    int      attributes;      // atributos seleccionados (los únicos que se subrayan)
    int      underline;       // subrayado común de esos atributos (-1 = distintos)
    TriState doubleLine;      // de las conexiones seleccionadas
    TriState arrow;
    TriState orthogonal;
} SelInfo;

// Resume lo seleccionado. Si no hay nada seleccionado, el tamaño de letra es el común a todos
// los símbolos y etiquetas (con texto) del diagrama (la barra lo aplica entonces a todos)
void SelGetInfo(const Selection *sel, const Document *doc, SelInfo *out);

// ¿El símbolo es un atributo (los únicos que llevan subrayado)?
bool ShapeTypeIsAttribute(ShapeType type);

// Tamaño de letra de los símbolos y de las etiquetas de las conexiones seleccionados (o de
// todos, si no hay selección). 'delta' != 0: suma ese valor a cada uno; si no, pone 'size'.
// Los símbolos crecen si su texto deja de caber
void SelSetFontSize(const Selection *sel, Document *doc, float size, float delta);

// Tamaño de letra de todos los símbolos y todas las etiquetas del diagrama
void DocSetAllFontSize(Document *doc, float size);

// Ancho y/o alto (unidades del lienzo; 0 = no cambiar) de los símbolos seleccionados.
// Cada uno conserva su centro; si no cabría en la hoja o su texto no cabría, se queda
// en el tamaño más cercano posible
void SelSetSize(const Selection *sel, Document *doc, float width, float height);

// Iguala el tamaño de los símbolos seleccionados al del primero que se seleccionó
void SelEqualizeSize(const Selection *sel, Document *doc);

// Subrayado de los atributos seleccionados: si todos lo tienen ya, se quita; si no, se pone
void SelToggleUnderline(const Selection *sel, Document *doc, Underline kind);

// Línea doble o flecha en las conexiones seleccionadas (igual que el modo ortogonal)
void SelToggleDoubleLine(const Selection *sel, Document *doc);
void SelToggleArrow(const Selection *sel, Document *doc);

#endif
