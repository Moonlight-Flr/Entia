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

// Pestaña del menú bajo el punto (0 Archivo, 1 Inicio, 2 Opciones) o -1
int          UiMenuTabAt(Rectangle menu, Vector2 point);
void         UiDrawLeftPanel(Rectangle r);
void         UiDrawDocArea(Rectangle tabs, Rectangle canvas, const char *fileName, bool saved);
ZoomControls UiStatusZoomControls(Rectangle statusBar);
void         UiDrawStatusBar(Rectangle r, int zoomPercent, const char *toolName,
                             const TextInput *zoomInput);

// Aviso flotante en la parte de abajo del lienzo ("✓ Exportado: ..."). 'alpha' de 0 a 1
// (para que se desvanezca al final)
void         UiDrawToast(Rectangle canvas, const char *text, float alpha);

// ---------- Texto en varias líneas ----------
// Una línea de un texto partido: apunta dentro del texto original (no termina en '\0')
typedef struct { const char *start; int length; } UiLine;

// Parte el texto en líneas que quepan en 'width' (por palabras; '\n' fuerza línea nueva).
// Devuelve cuántas líneas hay (aunque sean más de 'max': solo se rellenan las primeras 'max')
int  UiWrapText(const char *text, int size, float width, UiLine *lines, int max);

// Dibuja una línea de las anteriores
void UiDrawLine(UiLine line, float x, float y, int size, Color color);

#endif
