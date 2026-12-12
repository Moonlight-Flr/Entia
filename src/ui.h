// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"
#include "textinput.h"

// Zonas clicables del control de zoom de la barra inferior
typedef struct {
    Rectangle fit;     // botón "ajustar a la ventana"
    Rectangle minus;   // botón "-"
    Rectangle label;   // porcentaje (clic = escribir un valor)
    Rectangle plus;    // botón "+"
} ZoomControls;

void         UiDrawPanel(Rectangle r, Color fill, Color border, float radius);
// Barra superior: pestañas Archivo / Inicio / Opciones / Ayuda y el fondo de la zona de botones.
// (Los botones de cada pestaña los dibuja ribbon.c)
void         UiDrawTopBar(Rectangle menu, Rectangle ribbon, int activeTab);

// Pestaña del menú bajo el punto (0 Archivo, 1 Inicio, 2 Opciones, 3 Ayuda) o -1
int          UiMenuTabAt(Rectangle menu, Vector2 point);
void         UiSetExtensionsTab(bool shown);   // pestaña "Extensiones" (solo si hay alguna)
void         UiDrawLeftPanel(Rectangle r);
void         UiDrawCanvasArea(Rectangle canvas);   // fondo del lienzo
ZoomControls UiStatusZoomControls(Rectangle statusBar);
void         UiDrawStatusBar(Rectangle r, int zoomPercent, const char *toolName,
                             const TextInput *zoomInput);

// Aviso flotante en la parte de abajo del lienzo ("✓ Exportado: ..."). 'alpha' de 0 a 1
// (para que se desvanezca al final)
// Aviso abajo en el lienzo: con ✓ verde si algo salió bien (guardado, exportado) o con
// triángulo ámbar si no se pudo hacer (por ejemplo, ya hay 8 pestañas)
typedef enum { TOAST_OK, TOAST_WARNING } ToastKind;
void         UiDrawToast(Rectangle canvas, const char *text, ToastKind kind, float alpha);

// Texto que no cabe en 'maxWidth': se corta con "..." (sin partir letras con tilde).
// Si cabe, se copia tal cual
void UiEllipsize(const char *text, int size, float maxWidth, char *out, size_t outSize);

// Cuadro de ayuda (fondo oscuro, letra clara) con la esquina en (x, y); se mantiene dentro de
// la ventana
void UiDrawTooltip(const char *text, float x, float y);

// ---------- Texto en varias líneas ----------
// Una línea de un texto partido: apunta dentro del texto original (no termina en '\0')
typedef struct { const char *start; int length; } UiLine;

// Parte el texto en líneas que quepan en 'width' (por palabras; '\n' fuerza línea nueva).
// Devuelve cuántas líneas hay (aunque sean más de 'max': solo se rellenan las primeras 'max')
int  UiWrapText(const char *text, int size, float width, UiLine *lines, int max);

// Dibuja una línea de las anteriores
void UiDrawLine(UiLine line, float x, float y, int size, Color color);

#endif
