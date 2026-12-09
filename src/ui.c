#include <stdio.h>
#include "ui.h"
#include "theme.h"
#include "fonts.h"

// ---------- Utilidades internas ----------

// Dibuja un texto centrado dentro de un rectángulo
static void DrawTextCentered(const char *text, Rectangle r, int fontSize, Color color)
{
    float w = MeasureUiText(text, fontSize);
    DrawUiText(text, r.x + (r.width - w) / 2, r.y + (r.height - fontSize) / 2, fontSize, color);
}

// Botón pequeño: fondo resaltado cuando el ratón está encima
static void DrawSmallButton(Rectangle r, const char *text, int fontSize)
{
    if (CheckCollisionPointRec(GetMousePosition(), r))
        UiDrawPanel(r, COL_HOVER, BLANK, 4.0f);
    DrawTextCentered(text, r, fontSize, COL_TEXT);
}

// Icono "ajustar": cuatro esquinas, como un marco
static void DrawFitIcon(Rectangle r, Color color)
{
    float x0 = r.x + 6.0f, y0 = r.y + 6.0f;
    float x1 = r.x + r.width - 6.0f, y1 = r.y + r.height - 6.0f;
    float k = 4.0f, t = 1.5f;   // largo y grosor de cada esquina

    DrawLineEx((Vector2){ x0, y0 }, (Vector2){ x0 + k, y0 }, t, color);
    DrawLineEx((Vector2){ x0, y0 }, (Vector2){ x0, y0 + k }, t, color);
    DrawLineEx((Vector2){ x1, y0 }, (Vector2){ x1 - k, y0 }, t, color);
    DrawLineEx((Vector2){ x1, y0 }, (Vector2){ x1, y0 + k }, t, color);
    DrawLineEx((Vector2){ x0, y1 }, (Vector2){ x0 + k, y1 }, t, color);
    DrawLineEx((Vector2){ x0, y1 }, (Vector2){ x0, y1 - k }, t, color);
    DrawLineEx((Vector2){ x1, y1 }, (Vector2){ x1 - k, y1 }, t, color);
    DrawLineEx((Vector2){ x1, y1 }, (Vector2){ x1, y1 - k }, t, color);
}

// Porcentaje en modo edición: caja blanca, texto seleccionado o cursor parpadeante
static void DrawZoomInput(Rectangle r, const TextInput *in, int fontSize)
{
    UiDrawPanel(r, COL_PAGE, COL_ACCENT, 4.0f);

    float tw = MeasureUiText(in->buffer, fontSize);
    float pw = MeasureUiText("%", fontSize);
    float tx = (float)(int)(r.x + (r.width - (tw + 3 + pw)) / 2);
    float ty = (float)(int)(r.y + (r.height - fontSize) / 2);

    if (in->selectAll && in->length > 0) {
        DrawRectangleRec((Rectangle){ tx - 2, ty - 1, tw + 4, fontSize + 2.0f }, COL_ACCENT);
        DrawUiText(in->buffer, tx, ty, fontSize, COL_PAGE);
    } else {
        DrawUiText(in->buffer, tx, ty, fontSize, COL_TEXT);
        bool caretVisible = ((int)(GetTime() * 2.0)) % 2 == 0;   // parpadea 2 veces por segundo
        if (caretVisible) DrawRectangleRec((Rectangle){ tx + tw + 1, ty, 1, (float)fontSize }, COL_TEXT);
    }
    DrawUiText("%", tx + tw + 3, ty, fontSize, COL_TEXT_MUTED);
}

// ---------- Funciones públicas ----------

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
    int   fontSize = 16;
    float x = menu.x + 14;
    float textY = menu.y + (menu.height - fontSize) / 2;

    for (int i = 0; i < 3; i++) {
        float w = MeasureUiText(tabs[i], fontSize);
        if (i == activeTab) {
            DrawRectangleRec((Rectangle){ x - 6, ribbon.y - 3, w + 12, 3 }, COL_ACCENT);  // subrayado
            DrawUiText(tabs[i], x, textY, fontSize, COL_ACCENT);
        } else {
            DrawUiText(tabs[i], x, textY, fontSize, COL_TEXT);
        }
        x += w + 30;
    }

    DrawUiText("(aquí irán los botones de la pestaña activa)",
               ribbon.x + 14, ribbon.y + ribbon.height / 2 - 8, 14, COL_TEXT_MUTED);
}

void UiDrawLeftPanel(Rectangle r)
{
    UiDrawPanel(r, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);
    DrawUiText("Símbolos", r.x + 14, r.y + 12, 16, COL_TEXT);
    DrawLineEx((Vector2){ r.x + 8, r.y + 40 },
               (Vector2){ r.x + r.width - 8, r.y + 40 }, 1.0f, COL_PANEL_BORDER);
}

void UiDrawDocArea(Rectangle tabs, Rectangle canvas, const char *fileName, bool saved)
{
    // Fondo del lienzo (la hoja la dibuja canvas.c)
    UiDrawPanel(canvas, COL_CANVAS_BG, COL_PANEL_BORDER, UI_RADIUS);

    // Pestaña del documento: mismo color que el lienzo, para que parezcan una sola pieza
    char label[128];
    snprintf(label, sizeof label, saved ? "%s" : "%s*", fileName);
    int fontSize = 14;
    float tabW = MeasureUiText(label, fontSize) + 32;
    Rectangle tab = { tabs.x, tabs.y + 2, tabW, tabs.height - 2 + UI_RADIUS * 2 };
    UiDrawPanel(tab, COL_CANVAS_BG, BLANK, UI_RADIUS);
    DrawUiText(label, tab.x + 16, tabs.y + (tabs.height - fontSize) / 2 + 1,
               fontSize, saved ? COL_SAVED : COL_UNSAVED);
}

ZoomControls UiStatusZoomControls(Rectangle bar)
{
    const float btn    = bar.height - 6.0f;   // botones cuadrados
    const float labelW = 64.0f;
    ZoomControls zc;
    zc.plus  = (Rectangle){ bar.x + bar.width - 6.0f - btn, bar.y + 3.0f, btn, btn };
    zc.label = (Rectangle){ zc.plus.x - 4.0f - labelW, bar.y + 3.0f, labelW, btn };
    zc.minus = (Rectangle){ zc.label.x - 4.0f - btn, bar.y + 3.0f, btn, btn };
    zc.fit   = (Rectangle){ zc.minus.x - 10.0f - btn, bar.y + 3.0f, btn, btn };
    return zc;
}

void UiDrawStatusBar(Rectangle r, int zoomPercent, const char *toolName,
                     const TextInput *zoomInput)
{
    UiDrawPanel(r, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);

    // Izquierda: herramienta activa
    int fs = 14;
    DrawUiText(toolName, r.x + 14, r.y + (r.height - fs) / 2, fs, COL_TEXT_MUTED);

    // Derecha: control de zoom  [ajustar]  [−] 100% [+]
    ZoomControls zc = UiStatusZoomControls(r);

    if (CheckCollisionPointRec(GetMousePosition(), zc.fit))
        UiDrawPanel(zc.fit, COL_HOVER, BLANK, 4.0f);
    DrawFitIcon(zc.fit, COL_TEXT);

    DrawSmallButton(zc.minus, "−", 18);

    if (zoomInput->active) {
        DrawZoomInput(zc.label, zoomInput, fs);
    } else {
        char zoom[16];
        snprintf(zoom, sizeof zoom, "%d%%", zoomPercent);
        DrawSmallButton(zc.label, zoom, fs);
    }

    DrawSmallButton(zc.plus, "+", 18);
}
