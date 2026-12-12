// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef UISCALE_H
#define UISCALE_H

#include "raylib.h"

// Tamaño de la interfaz (escala de Windows al 125 %, 150 %... o la elegida en Opciones).
//
// Toda la interfaz se calcula y se dibuja en "unidades de interfaz" (las de siempre, como si
// la escala fuera 100 %) y al dibujar se amplía por la escala. Así:
//  - el ratón se lee ya en esas unidades (SetMouseScale);
//  - las letras se preparan al tamaño real en pantalla (se ven nítidas, no ampliadas);
//  - el recorte (scissor) y la cámara del lienzo se ajustan aquí.
// Por eso en la interfaz se usan estas funciones en lugar de las de raylib:
//   BeginDrawing      -> UiBeginDrawing
//   GetScreenWidth/H  -> UiScreenWidth/Height
//   BeginScissorMode  -> UiBeginScissor     EndScissorMode -> UiEndScissor
//   BeginMode2D       -> UiBeginCamera      EndMode2D      -> UiEndCamera

#define UI_SCALE_MIN 1.0f
#define UI_SCALE_MAX 2.0f

float UiScale(void);
void  UiScaleSet(float scale);     // (también cambia la escala del ratón)

// Escala que pide el sistema para la pantalla donde está la ventana (1.0, 1.25, 1.5...)
float UiSystemScale(void);

void  UiBeginDrawing(void);
float UiScreenWidth(void);
float UiScreenHeight(void);

void  UiBeginScissor(Rectangle r);
void  UiEndScissor(void);

void  UiBeginCamera(Camera2D camera);
void  UiEndCamera(void);

#endif
