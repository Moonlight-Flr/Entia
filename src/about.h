// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef ABOUT_H
#define ABOUT_H

#include "raylib.h"

// Ventana "Acerca de" (versión, autor, créditos) con una segunda página de licencias.
// Es modal: mientras está abierta, el resto de Entia no responde.
//
// Uso: justo antes de EndDrawing(), AboutCaptureBackground() guarda el fotograma (se verá
// oscurecido detrás); después de EndDrawing(), AboutRun() muestra la ventana con su propio
// bucle y vuelve al cerrarla. Si en ese tiempo se pide cerrar Entia (la X de la ventana),
// vuelve enseguida y WindowShouldClose() sigue indicándolo
Texture2D AboutCaptureBackground(void);
void      AboutRun(Texture2D background);   // libera la textura al terminar

#endif
