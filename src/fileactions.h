// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef FILEACTIONS_H
#define FILEACTIONS_H

#include "document.h"
#include "history.h"
#include "filestate.h"
#include "ribbon.h"

// Pestaña Archivo y sus atajos: guardar, guardar como, exportar a PDF o PNG y copiar como
// imagen. Pregunta dónde cuando hace falta y avisa del resultado (notice.h).
// (Nuevo y Abrir no están aquí: abren pestañas, de eso se encarga main)
void FileActionRun(RibbonItem action, Document *doc, History *history, FileState *file);

#endif
