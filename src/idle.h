// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef IDLE_H
#define IDLE_H

#include <stdbool.h>

// Dibujar solo cuando hace falta. Si no se toca nada y no hay nada moviéndose, el bucle se
// detiene en IdleWait hasta que llega algo (ratón, teclado, ventana...) o pasa el tiempo
// indicado. Así, con Entia quieto, casi no se gasta procesador, gráfica ni batería.
//
// Cada vuelta del bucle se sigue dibujando entera (lo que haya cambiado se ve en el momento);
// lo único que cambia es que, en reposo, las vueltas se espacian.

// ¿Ha llegado algo desde la vuelta anterior? (ratón, botones, rueda, teclas, cambio de tamaño,
// archivos soltados, foco de la ventana)
bool IdleHadInput(void);

// Espera hasta que llegue algo o pasen 'seconds' segundos
void IdleWait(double seconds);

#endif
