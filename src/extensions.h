// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef EXTENSIONS_H
#define EXTENSIONS_H

#include <stdbool.h>
#include "entia_extension.h"

// Carga y uso de extensiones (ver entia_extension.h). Busca en la carpeta "extensiones" junto
// al programa; sin ella no hace nada.

#define EXTENSIONS_MAX 8

void ExtensionsLoad(void);
void ExtensionsUnload(void);   // al cerrar Entia

int                   ExtensionsCount(void);
const EntiaExtension *ExtensionsGet(int index);

// Interruptores de todas las extensiones, seguidos (para la pestaña Opciones)
int         ExtensionsToggleCount(void);
const char *ExtensionsToggleLabel(int index);
const char *ExtensionsToggleTooltip(int index);
bool        ExtensionsToggleOn(int index);
void        ExtensionsToggleFlip(int index);

// Ajustes numéricos de todas las extensiones, seguidos (para la pestaña Opciones)
int         ExtensionsNumberCount(void);
const char *ExtensionsNumberLabel(int index);
const char *ExtensionsNumberTooltip(int index);
void        ExtensionsNumberText(int index, char *out, int size);   // "50%"
bool        ExtensionsNumberCanStep(int index, int direction);      // -1 bajar, +1 subir
void        ExtensionsNumberStep(int index, int direction);

// Cada fotograma (userActive: se ha usado el ratón o el teclado en Entia; canvas: zona del lienzo)
void ExtensionsFrame(bool userActive, int canvasX, int canvasY, int canvasWidth, int canvasHeight);

// Lo que quieran mostrar en el centro del lienzo (encima de todo)
void ExtensionsDrawOverlays(void);
bool ExtensionsShowingOverlay(void);   // ¿alguna está mostrando algo (que se mueve)?

// ¿Hay algún aviso pendiente (de una extensión o de un problema al cargarlas)?
bool ExtensionsTakeNotice(char *out, int size, bool *warning);

#endif
