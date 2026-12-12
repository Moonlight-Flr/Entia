// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef APPWINDOW_H
#define APPWINDOW_H

#include <stdbool.h>

// La ventana principal de Entia: crearla a su tamaño, el tamaño de la interfaz, el título y
// el cursor del ratón

// Crea la ventana (oculta), la ajusta al tamaño de la interfaz ('uiScalePercent': 0 = el de
// Windows), la centra en la pantalla y la muestra
void AppWindowOpen(int uiScalePercent);

// Cada fotograma: si cambió el tamaño elegido, o la ventana pasó a una pantalla con otra
// escala de Windows (en automático), se aplica (letras, ratón y tamaño mínimo de la ventana)
void AppWindowUpdateScale(int uiScalePercent);

// Botones − y + del tamaño de la interfaz: el siguiente tamaño (en %), o 0 si no hay
int  AppWindowNextUiStep(int direction);

// Título: "Entia - Nombre" (con * si hay cambios sin guardar). Solo se cambia cuando hace falta
void AppWindowSetTitle(const char *docName, bool dirty);

// Cursor del ratón (solo se cambia cuando hace falta). Si otra parte lo cambia por su cuenta
// (las ventanas modales), se avisa con AppWindowCursorChanged
void AppWindowSetCursor(int cursor);
void AppWindowCursorChanged(int cursor);

// Anula la petición de cerrar la ventana (al pulsar la X). Se usa cuando, tras preguntar si
// se guardan los cambios, el usuario elige "Cancelar"
void AppCancelClose(void);

#endif
