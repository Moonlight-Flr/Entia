#include "layout.h"
#include "theme.h"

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

    L.leftPanel = (Rectangle){ g, top, (float)panelW, bottom - top };

    float cx = L.leftPanel.x + L.leftPanel.width + g;   // x donde empieza el área del documento
    float cw = W - g - cx;                               // ancho del área del documento

    L.docTabs = (Rectangle){ cx, top, cw, UI_DOCTABS_H };
    L.canvas  = (Rectangle){ cx, top + UI_DOCTABS_H, cw, bottom - (top + UI_DOCTABS_H) };

    return L;
}
