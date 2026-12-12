// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef SHORTCUTS_H
#define SHORTCUTS_H

#include <stdbool.h>
#include "actions.h"

// Atajos de teclado (los que no son de herramientas, pestañas ni zoom, que siguen en main).
// La lista completa está en docs/ATAJOS.md

// Los que cambian el diagrama o las preferencias: deshacer y rehacer, flechas, R, O, I, G,
// portapapeles, Supr y Ctrl+A. Llamar solo si no se está escribiendo en ningún campo.
// 'nudging' queda en true mientras se mantiene pulsada una flecha
void       ShortcutsEdit(const EditTarget *t, bool *nudging);

// Los de archivo: Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Mayús+S, Ctrl+E y Ctrl+Mayús+C (este último,
// no mientras se escribe en un símbolo). RB_NONE si no se ha pulsado ninguno
RibbonItem ShortcutsFile(bool typingInShape);

#endif
