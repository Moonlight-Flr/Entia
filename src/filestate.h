// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef FILESTATE_H
#define FILESTATE_H

#include <stdbool.h>
#include <stddef.h>
#include "document.h"
#include "history.h"
#include "platform.h"

// El archivo del diagrama abierto: dónde está guardado y si tiene cambios sin guardar
typedef struct {
    char path[PLATFORM_PATH_MAX];   // ruta completa (vacía: aún no se ha guardado nunca)
    int  savedState;                // número de estado del historial cuando se guardó
} FileState;

// Diagrama nuevo, sin archivo (el estado actual del historial cuenta como "guardado")
void FileStateReset(FileState *fs, const History *history);

// Nombre para mostrar: el del archivo sin carpeta ni extensión, o "Sin título"
void FileStateName(const FileState *fs, char *out, size_t size);

// ¿Hay cambios sin guardar?
bool FileStateIsDirty(const FileState *fs, const History *history);

// Guardar. Si aún no tiene archivo, o 'askPath' es true (Guardar como), pregunta dónde.
// Devuelve false si se cancela o no se pudo escribir (en ese caso ya se ha avisado)
bool FileStateSave(FileState *fs, const Document *doc, const History *history, bool askPath);

// Antes de cerrar un diagrama: si hay cambios, pregunta si se guardan (nombrándolo 'name').
// Devuelve true si se puede continuar (guardado o descartado) y false si se canceló
bool FileStateConfirmDiscard(FileState *fs, const Document *doc, const History *history, const char *name);

// Carga el archivo 'path' en 'doc' (si no se puede, avisa). Devuelve true si se ha abierto
// (quien llama debe reiniciar el historial y luego llamar a FileStateOpened)
bool FileStateLoad(FileState *fs, Document *doc, const char *path);

// Tras abrir y reiniciar el historial: el estado actual pasa a ser el "guardado"
void FileStateOpened(FileState *fs, const History *history);

// Ruta propuesta para exportar: la del diagrama con otra extensión (o "Diagrama.ext")
void FileStateSuggestPath(const FileState *fs, const char *ext, char *out, size_t size);

#endif
