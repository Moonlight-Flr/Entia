// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef CHOICEMENU_H
#define CHOICEMENU_H

#include <stdbool.h>
#include "raylib.h"

// Lista de un desplegable (los de las extensiones), debajo de su caja. Es modal, como
// "Recientes": tiene su propio bucle y vuelve al elegir una opción que se acepta, al pulsar Esc
// o al hacer clic fuera (entonces se queda la que había; ese clic no hace nada más).
//
// Al elegir una, se pregunta a 'accept': si la rechaza (por ejemplo, la extensión ha abierto
// una ventana y se ha cancelado), la lista sigue abierta.
//
// 'background' es el fotograma capturado con AboutCaptureBackground() (se libera al terminar)

typedef bool (*ChoiceAcceptFn)(int option, void *user);

// Devuelve la opción aceptada, o -1 si se ha cerrado sin cambiar
int ChoiceMenuRun(Texture2D background, Rectangle box, const char *const *options, int count,
                  int selected, ChoiceAcceptFn accept, void *user);

#endif
