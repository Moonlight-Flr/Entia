#include <stdio.h>
#include "ui.h"
#include "theme.h"

// Dibuja un rectángulo con esquinas redondeadas de radio fijo (en píxeles)
void UiDrawPanel(Rectangle r, Color fill, Color border, float radius)
{
    float minSide = (r.width < r.height) ? r.width : r.height;
    float roundness = (minSide > 0.0f) ? (2.0f * radius) / minSide : 0.0f;
    if (roundness > 1.0f) roundness = 1.0f;

    DrawRectangleRounded(r, roundness, 8, fill);
    if (border.a > 0) DrawRectangleRoundedLinesEx(r, roundness, 8, 1.0f, border);
}

void UiDrawTopBar(Rectangle menu, Rectangle ribbon, int activeTab)
{
    // Menú y botones forman un solo bloque visual
    Rectangle whole = { menu.x, menu.y, menu.width, menu.height + ribbon.height };
    UiDrawPanel(whole, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);
    DrawLineEx((Vector2){ menu.x + 8, ribbon.y },
               (Vector2){ menu.x + menu.width - 8, ribbon.y }, 1.0f, COL_PANEL_BORDER);

    const char *tabs[] = { "Archivo", "Inicio", "Opciones" };
    int fontSize = 18;
    int x = (int)menu.x + 14;
    int textY = (int)(menu.y + (menu.height - fontSize) / 2);

    for (int i = 0; i < 3; i++) {
        int w = MeasureText(tabs[i], fontSize);
        if (i == activeTab) {
            DrawRectangle(x - 6, (int)(ribbon.y - 3), w + 12, 3, COL_ACCENT);  // subrayado
            DrawText(tabs[i], x, textY, fontSize, COL_ACCENT);
        } else {
            DrawText(tabs[i], x, textY, fontSize, COL_TEXT);
        }
        x += w + 30;
    }

    DrawText("(aqui iran los botones de la pestana activa)",
             (int)ribbon.x + 14, (int)(ribbon.y + ribbon.height / 2 - 8), 16, COL_TEXT_MUTED);
}

void UiDrawLeftPanel(Rectangle r)
{
    UiDrawPanel(r, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);
    DrawText("Simbolos", (int)r.x + 14, (int)r.y + 12, 18, COL_TEXT);
    DrawLineEx((Vector2){ r.x + 8, r.y + 40 },
               (Vector2){ r.x + r.width - 8, r.y + 40 }, 1.0f, COL_PANEL_BORDER);
}

void UiDrawDocArea(Rectangle tabs, Rectangle canvas, const char *fileName, bool saved)
{
    // Fondo del lienzo
    UiDrawPanel(canvas, COL_CANVAS_BG, COL_PANEL_BORDER, UI_RADIUS);

    // Pestaña del documento: mismo color que el lienzo, para que parezcan una sola pieza
    char label[128];
    snprintf(label, sizeof label, saved ? "%s" : "%s*", fileName);
    int fontSize = 16;
    float tabW = (float)(MeasureText(label, fontSize) + 32);
    Rectangle tab = { tabs.x, tabs.y + 2, tabW, tabs.height - 2 + UI_RADIUS * 2 };
    UiDrawPanel(tab, COL_CANVAS_BG, BLANK, UI_RADIUS);
    DrawText(label, (int)tab.x + 16, (int)(tabs.y + (tabs.height - fontSize) / 2 + 1),
             fontSize, saved ? COL_SAVED : COL_UNSAVED);

    // Hoja A4 horizontal (297 x 210 mm) centrada y ajustada al espacio disponible
    float pad = 24.0f;
    float pw = 297.0f, ph = 210.0f;
    float sx = (canvas.width  - 2 * pad) / pw;
    float sy = (canvas.height - 2 * pad) / ph;
    float s = (sx < sy) ? sx : sy;
    if (s < 0.0f) s = 0.0f;

    Rectangle page = {
        canvas.x + (canvas.width  - pw * s) / 2,
        canvas.y + (canvas.height - ph * s) / 2,
        pw * s, ph * s
    };
    DrawRectangleRec((Rectangle){ page.x + 3, page.y + 3, page.width, page.height },
                     (Color){ 0, 0, 0, 30 });                 // sombra suave
    DrawRectangleRec(page, COL_PAGE);
    DrawRectangleLinesEx(page, 1.0f, COL_PANEL_BORDER);
    DrawText("A4 horizontal", (int)page.x + 12, (int)page.y + 12, 16, COL_TEXT_MUTED);
}

void UiDrawStatusBar(Rectangle r, int zoomPercent)
{
    UiDrawPanel(r, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);
    int fs = 16;
    int ty = (int)(r.y + (r.height - fs) / 2);

    DrawText("Listo", (int)r.x + 14, ty, fs, COL_TEXT_MUTED);

    char zoom[32];
    snprintf(zoom, sizeof zoom, "-   %d%%   +", zoomPercent);
    int w = MeasureText(zoom, fs);
    DrawText(zoom, (int)(r.x + r.width - w - 14), ty, fs, COL_TEXT);
}