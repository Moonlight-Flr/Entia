#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"

// Zonas clicables del control de zoom de la barra inferior
typedef struct {
    Rectangle minus;   // botón "-"
    Rectangle label;   // porcentaje (clic = ajustar a la ventana)
    Rectangle plus;    // botón "+"
} ZoomControls;

void         UiDrawPanel(Rectangle r, Color fill, Color border, float radius);
void         UiDrawTopBar(Rectangle menu, Rectangle ribbon, int activeTab);
void         UiDrawLeftPanel(Rectangle r);
void         UiDrawDocArea(Rectangle tabs, Rectangle canvas, const char *fileName, bool saved);
ZoomControls UiStatusZoomControls(Rectangle statusBar);
void         UiDrawStatusBar(Rectangle r, int zoomPercent, const char *toolName);

#endif