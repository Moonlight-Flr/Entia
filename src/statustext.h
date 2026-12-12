// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef STATUSTEXT_H
#define STATUSTEXT_H

#include <stddef.h>
#include "canvas.h"
#include "texteditor.h"
#include "connecttool.h"
#include "placement.h"
#include "selection.h"

// Texto de la barra de estado: el aviso del momento (notice.h) o, si no hay, una ayuda corta
// de lo que se está haciendo (escribir, conectar, colocar, lo seleccionado...)
void StatusTextBuild(char *out, size_t size, Tool tool, const TextEditor *editor,
                     const ConnectTool *connectTool, const Placement *placement,
                     const Selection *selection, const Document *doc);

#endif
