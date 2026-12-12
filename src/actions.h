// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef ACTIONS_H
#define ACTIONS_H

#include <stdbool.h>
#include "ribbon.h"
#include "document.h"
#include "history.h"
#include "selection.h"
#include "texteditor.h"
#include "clipboard.h"

// Lo que hacen los botones de la barra (los que no abren ventanas ni pestañas, que siguen en
// main) y lo que la barra necesita saber para pintarlos

// El diagrama sobre el que se trabaja (el de la pestaña activa)
typedef struct {
    Document   *doc;
    History    *history;
    Selection  *selection;
    TextEditor *editor;
    Clipboard  *clipboard;
} EditTarget;

// Estado de cada botón: activo, desactivado o pulsado
RibbonState ActionsRibbonState(const History *history, Tool tool, const Selection *sel,
                               const Document *doc, const Clipboard *clipboard, bool helpOpen);

// Botones que cambian el diagrama: deshacer, portapapeles, letra, tamaño, subrayado,
// conexiones, alinear y repartir, tamaño de la hoja... true si era uno de ellos
bool ActionsEdit(RibbonAction act, const RibbonState *st, const EditTarget *t);

// Preferencias (imán, rejilla, flecha, tema, tamaño de la interfaz...) y botones de las
// extensiones. true si era uno de ellos
bool ActionsPreference(RibbonItem item);

#endif
