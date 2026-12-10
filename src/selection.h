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

#endif
