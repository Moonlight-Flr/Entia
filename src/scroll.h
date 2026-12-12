// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef SCROLL_H
#define SCROLL_H

#include "raylib.h"

// Rueda del ratón y desplazamiento con dos dedos en el touchpad.
//
// raylib solo guarda el último movimiento recibido en cada fotograma: si en el mismo
// fotograma llegan uno horizontal y otro vertical (lo normal al mover en diagonal con el
// touchpad), se pierde uno de los dos y el desplazamiento sale "en escalera".
// Este módulo los suma todos para que el movimiento diagonal sea suave.

// Empieza a recoger los movimientos. Llamar una vez, después de InitWindow()
void    ScrollInit(void);

// Movimiento acumulado en este fotograma (x: horizontal, y: vertical)
Vector2 ScrollGetMove(void);

// Pone el acumulado a cero. Llamar una vez por fotograma, justo antes de EndDrawing()
void    ScrollEndFrame(void);

#endif
