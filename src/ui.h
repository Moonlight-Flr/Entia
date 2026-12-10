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
// Barra superior: pestañas Archivo / Inicio / Opciones y el fondo de la zona de botones.
// (Los botones de Inicio los dibuja ribbon.c; las demás pestañas aún están vacías)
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

#endif
