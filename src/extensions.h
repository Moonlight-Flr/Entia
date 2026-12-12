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

// Cada extensión es un grupo en la pestaña Extensiones: su nombre y cuántos controles de cada
// clase pone (en las listas "de todas" de abajo van seguidos, extensión tras extensión)
const char *ExtensionsName(int index);
int         ExtensionsToggleCountOf(int index);
int         ExtensionsNumberCountOf(int index);
int         ExtensionsChoiceCountOf(int index);

// Interruptores de todas las extensiones, seguidos
int         ExtensionsToggleCount(void);
const char *ExtensionsToggleLabel(int index);
const char *ExtensionsToggleTooltip(int index);
bool        ExtensionsToggleOn(int index);
bool        ExtensionsToggleEnabled(int index);   // (si no, en gris: ver isEnabled)
void        ExtensionsToggleFlip(int index);

// Ajustes numéricos de todas las extensiones, seguidos
int         ExtensionsNumberCount(void);
const char *ExtensionsNumberLabel(int index);
const char *ExtensionsNumberTooltip(int index);
void        ExtensionsNumberText(int index, char *out, int size);   // "50%"
bool        ExtensionsNumberEnabled(int index);
bool        ExtensionsNumberCanStep(int index, int direction);      // -1 bajar, +1 subir
void        ExtensionsNumberStep(int index, int direction);

// Desplegables de todas las extensiones, seguidos (versión 2 de la interfaz)
int         ExtensionsChoiceCount(void);
const char *ExtensionsChoiceLabel(int index);
const char *ExtensionsChoiceTooltip(int index);
int         ExtensionsChoiceOptionCount(int index);
const char *ExtensionsChoiceOption(int index, int option);
bool        ExtensionsChoiceEnabled(int index);
int         ExtensionsChoiceSelected(int index);              // -1 si ninguna
bool        ExtensionsChoiceTry(int index, int option);       // ¿la acepta la extensión?

// Cada fotograma (userActive: se ha usado el ratón o el teclado en Entia; canvas: zona del lienzo)
void ExtensionsFrame(bool userActive, int canvasX, int canvasY, int canvasWidth, int canvasHeight);

// Lo que quieran mostrar en el centro del lienzo (encima de todo)
void ExtensionsDrawOverlays(void);
bool ExtensionsShowingOverlay(void);   // ¿alguna está mostrando algo (que se mueve)?

// ¿Hay algún aviso pendiente (de una extensión o de un problema al cargarlas)?
bool ExtensionsTakeNotice(char *out, int size, bool *warning);

#endif
