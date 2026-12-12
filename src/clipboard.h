// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include <stdbool.h>
#include "document.h"
#include "selection.h"

// Portapapeles propio de Entia: una copia de símbolos y de las conexiones que los unen.
// (El texto que se copia mientras se escribe va al portapapeles del sistema, aparte)
typedef struct {
    Shape      *shapes;
    int         count;
    Connection *conns;
    int         connCount;
    int         pasteCount;   // veces que se ha pegado esta copia (cada vez, un poco más desplazado)
} Clipboard;

void ClipboardInit(Clipboard *cb);
void ClipboardFree(Clipboard *cb);
bool ClipboardIsEmpty(const Clipboard *cb);

// Copia los símbolos seleccionados y las conexiones que unen dos de ellos.
// Devuelve false si no hay ningún símbolo seleccionado (el portapapeles no cambia)
bool ClipboardCopy(Clipboard *cb, const Selection *sel, const Document *doc);

// Pega una copia en el documento, desplazada y siempre dentro de la hoja.
// Lo pegado queda seleccionado. Devuelve false si no hay nada que pegar o no hay memoria
bool ClipboardPaste(Clipboard *cb, Document *doc, Selection *sel);

// Duplica lo seleccionado sin tocar el portapapeles
bool SelDuplicate(Selection *sel, Document *doc);

#endif
