// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef CONNECTTOOL_H
#define CONNECTTOOL_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "document.h"

// Herramienta para crear conexiones:
//   1) clic en un tipo de conexión del panel (queda elegido hasta pulsar Esc o C)
//   2) clic en el primer símbolo y clic en el segundo
//      (también vale pulsar en el primero, arrastrar y soltar sobre el segundo)
typedef struct {
    int  armedIndex;        // fila del panel elegida (-1 = herramienta inactiva)
    int  sourceId;          // primer símbolo ya elegido (-1 = todavía ninguno)
    bool pressedOnSource;   // el botón sigue pulsado desde que se eligió el primero
} ConnectTool;

void ConnectToolInit(ConnectTool *t);

// Desactiva la herramienta por completo
void ConnectToolCancel(ConnectTool *t);

// Esc: si hay un primer símbolo elegido, lo suelta; si no, desactiva la herramienta
void ConnectToolEscape(ConnectTool *t);

bool ConnectToolIsArmed(const ConnectTool *t);
bool ConnectToolHasSource(const ConnectTool *t);
int  ConnectToolHighlightIndex(const ConnectTool *t);
const char *ConnectToolKindName(const ConnectTool *t);

// Procesa el ratón. Devuelve el identificador de la conexión creada, o -1 si no se creó ninguna
int  ConnectToolUpdate(ConnectTool *t, Rectangle panel, Rectangle canvas,
                       const CanvasView *view, Document *doc);

// Vista previa: línea desde el primer símbolo hasta el ratón y resaltado de los símbolos
void ConnectToolDraw(const ConnectTool *t, Rectangle canvas, const CanvasView *view,
                     const Document *doc);

#endif
