// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef RECENTMENU_H
#define RECENTMENU_H

#include "raylib.h"

// Lista desplegable de "Recientes" (pestaña Archivo), debajo de su botón. Es modal, como
// "Acerca de": tiene su propio bucle y vuelve al elegir algo, al pulsar Esc o al hacer clic
// fuera (ese clic no hace nada más, como en los menús de Windows).
//
// 'background' es el fotograma capturado con AboutCaptureBackground() (se libera al terminar)

#define RECENT_MENU_NONE  (-1)   // cerrado sin elegir
#define RECENT_MENU_CLEAR (-2)   // "Vaciar la lista"

int RecentMenuRun(Texture2D background, Rectangle button);   // índice en la lista de recientes

#endif
