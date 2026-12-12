// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include "layout.h"
#include "theme.h"

#define LAYOUT_CANVAS_MIN_W 300.0f   // ancho mínimo del lienzo (el panel se estrecha antes)

Layout LayoutCompute(int screenW, int screenH, int panelW)
{
    Layout L;
    float g = UI_GAP;
    float W = (float)screenW;
    float H = (float)screenH;

    // Barra superior: menú + zona de botones, ocupando todo el ancho
    L.menuBar = (Rectangle){ g, g, W - 2*g, UI_MENU_H };
    L.ribbon  = (Rectangle){ g, L.menuBar.y + L.menuBar.height, W - 2*g, UI_RIBBON_H };

    // Barra de estado abajo
    L.statusBar = (Rectangle){ g, H - g - UI_STATUS_H, W - 2*g, UI_STATUS_H };

    // Zona central: entre la barra superior y la de estado
    float top    = L.ribbon.y + L.ribbon.height + g;
    float bottom = L.statusBar.y - g;

    // Con la ventana estrecha, el panel cede para que al lienzo le quede sitio
    float panel = (float)panelW, room = W - 3*g - LAYOUT_CANVAS_MIN_W;
    if (panel > room)             panel = room;
    if (panel < UI_PANEL_MIN_W)   panel = UI_PANEL_MIN_W;
    L.leftPanel = (Rectangle){ g, top, panel, bottom - top };

    float cx = L.leftPanel.x + L.leftPanel.width + g;   // x donde empieza el área del documento
    float cw = W - g - cx;                               // ancho del área del documento

    L.docTabs = (Rectangle){ cx, top, cw, UI_DOCTABS_H };
    L.canvas  = (Rectangle){ cx, top + UI_DOCTABS_H, cw, bottom - (top + UI_DOCTABS_H) };

    return L;
}