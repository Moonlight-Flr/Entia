// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <string.h>
#include <stdio.h>
#include "ui.h"
#include "theme.h"
#include "fonts.h"
#include "uiscale.h"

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
    UiDrawPanel(r, COL_FIELD, COL_ACCENT, 4.0f);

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

static const char *MENU_TABS[] = { "Archivo", "Inicio", "Opciones", "Ayuda", "Extensiones" };
#define MENU_FONT      16

static int MENU_TAB_COUNT = 4;   // la de Extensiones, solo si hay alguna

void UiSetExtensionsTab(bool shown) { MENU_TAB_COUNT = shown ? 5 : 4; }

// Zona de cada pestaña del menú (texto con un poco de margen alrededor)
static Rectangle MenuTabRect(Rectangle menu, int index)
{
    float x = menu.x + 14;
    for (int i = 0; i < index; i++) x += MeasureUiText(MENU_TABS[i], MENU_FONT) + 30;
    float w = MeasureUiText(MENU_TABS[index], MENU_FONT);
    return (Rectangle){ x - 8, menu.y, w + 16, menu.height };
}

int UiMenuTabAt(Rectangle menu, Vector2 point)
{
    for (int i = 0; i < MENU_TAB_COUNT; i++)
        if (CheckCollisionPointRec(point, MenuTabRect(menu, i))) return i;
    return -1;
}

void UiDrawTopBar(Rectangle menu, Rectangle ribbon, int activeTab)
{
    // Menú y botones forman un solo bloque visual
    Rectangle whole = { menu.x, menu.y, menu.width, menu.height + ribbon.height };
    UiDrawPanel(whole, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);
    DrawLineEx((Vector2){ menu.x + 8, ribbon.y },
               (Vector2){ menu.x + menu.width - 8, ribbon.y }, 1.0f, COL_PANEL_BORDER);

    float textY = menu.y + (menu.height - MENU_FONT) / 2;
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < MENU_TAB_COUNT; i++) {
        Rectangle r = MenuTabRect(menu, i);
        float     x = r.x + 8, w = r.width - 16;
        if (i == activeTab) {
            DrawRectangleRec((Rectangle){ x - 6, ribbon.y - 3, w + 12, 3 }, COL_ACCENT);  // subrayado
            DrawUiText(MENU_TABS[i], x, textY, MENU_FONT, COL_ACCENT);
        } else {
            if (CheckCollisionPointRec(mouse, r))
                UiDrawPanel((Rectangle){ r.x, r.y + 3, r.width, r.height - 6 }, COL_HOVER, BLANK, 4.0f);
            DrawUiText(MENU_TABS[i], x, textY, MENU_FONT, COL_TEXT);
        }
    }
}

void UiDrawLeftPanel(Rectangle r)
{
    UiDrawPanel(r, COL_PANEL, COL_PANEL_BORDER, UI_RADIUS);
    DrawUiText("Símbolos", r.x + 14, r.y + 12, 16, COL_TEXT);
    DrawLineEx((Vector2){ r.x + 8, r.y + 40 },
               (Vector2){ r.x + r.width - 8, r.y + 40 }, 1.0f, COL_PANEL_BORDER);
}

void UiDrawCanvasArea(Rectangle canvas)
{
    // Fondo del lienzo (la hoja la dibuja canvas.c; las pestañas, tabstrip.c)
    UiDrawPanel(canvas, COL_CANVAS_BG, COL_PANEL_BORDER, UI_RADIUS);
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

    // Derecha: control de zoom  [ajustar]  [−] 100% [+]
    ZoomControls zc = UiStatusZoomControls(r);

    // Izquierda: herramienta activa o ayuda (cortada con "..." si no cabe antes del zoom)
    int  fs = 14;
    char fitted[512];
    UiEllipsize(toolName, fs, zc.fit.x - 16.0f - (r.x + 14), fitted, sizeof fitted);
    DrawUiText(fitted, r.x + 14, r.y + (r.height - fs) / 2, fs, COL_TEXT_MUTED);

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

void UiDrawToast(Rectangle canvas, const char *text, ToastKind kind, float alpha)
{
    if (alpha <= 0.0f) return;
    int   fs = 15;
    float tw = MeasureUiText(text, fs);
    float w  = tw + 48.0f, h = 36.0f;
    Rectangle box = { canvas.x + (canvas.width - w) / 2, canvas.y + canvas.height - h - 18.0f, w, h };

    // (el borde fino apenas se ve en claro, y separa el aviso del fondo en modo oscuro)
    UiDrawPanel(box, Fade((Color){ 40, 44, 52, 255 }, 0.92f * alpha), Fade(COL_PANEL_BORDER, alpha), 10.0f);

    float cx = box.x + 21, cy = box.y + h / 2;
    if (kind == TOAST_WARNING) {
        // Triángulo ámbar con "!" (los vértices en sentido antihorario, como pide raylib)
        Color amber = Fade((Color){ 245, 180, 50, 255 }, alpha);
        DrawTriangle((Vector2){ cx, cy - 8 }, (Vector2){ cx - 9, cy + 7 }, (Vector2){ cx + 9, cy + 7 }, amber);
        Color mark = Fade((Color){ 40, 44, 52, 255 }, alpha);
        DrawLineEx((Vector2){ cx, cy - 3 }, (Vector2){ cx, cy + 2 }, 2.0f, mark);
        DrawCircleV((Vector2){ cx, cy + 4.8f }, 1.1f, mark);
    } else {
        // Marca de "hecho" (✓) dibujada con dos trazos, en verde
        Color   ok = Fade((Color){ 90, 200, 120, 255 }, alpha);
        Vector2 a  = { cx - 7, cy }, b = { cx - 2, cy + 5 }, c = { cx + 7, cy - 6 };
        DrawLineEx(a, b, 2.4f, ok);
        DrawLineEx(b, c, 2.4f, ok);
    }
    DrawUiText(text, box.x + 36, box.y + (h - fs) / 2, fs, Fade((Color){ 245, 246, 248, 255 }, alpha));
}

// ---------- Texto en varias líneas ----------

static float MeasureSpan(const char *start, int length, int size)
{
    char buf[512];
    if (length > (int)sizeof buf - 1) length = (int)sizeof buf - 1;
    memcpy(buf, start, (size_t)length);
    buf[length] = '\0';
    return MeasureUiText(buf, size);
}

int UiWrapText(const char *text, int size, float width, UiLine *lines, int max)
{
    int count = 0;
    const char *p = text;
    for (;;) {
        // Un párrafo: hasta el siguiente '\n' o el final
        const char *end = strchr(p, '\n');
        if (end == NULL) end = p + strlen(p);

        const char *lineStart = p;
        const char *lastFit   = NULL;    // final de la última palabra que cabe
        const char *q         = p;
        if (q == end) {                  // párrafo vacío: línea en blanco
            if (count < max) lines[count] = (UiLine){ p, 0 };
            count++;
        }
        while (q < end) {
            const char *wordEnd = q;
            while (wordEnd < end && *wordEnd != ' ') wordEnd++;
            if (lastFit != NULL && MeasureSpan(lineStart, (int)(wordEnd - lineStart), size) > width) {
                if (count < max) lines[count] = (UiLine){ lineStart, (int)(lastFit - lineStart) };
                count++;
                while (q < end && *q == ' ') q++;   // los espacios del corte no empiezan línea
                lineStart = q;
                lastFit   = NULL;
                continue;
            }
            lastFit = wordEnd;
            q = wordEnd;
            while (q < end && *q == ' ') q++;
            if (q >= end) {
                if (count < max) lines[count] = (UiLine){ lineStart, (int)(lastFit - lineStart) };
                count++;
            }
        }
        if (*end == '\0') break;
        p = end + 1;
    }
    return count;
}

void UiDrawLine(UiLine line, float x, float y, int size, Color color)
{
    char buf[512];
    int  n = (line.length < (int)sizeof buf - 1) ? line.length : (int)sizeof buf - 1;
    memcpy(buf, line.start, (size_t)n);
    buf[n] = '\0';
    DrawUiText(buf, x, y, size, color);
}

// ---------- Texto cortado y ayudas ----------

void UiEllipsize(const char *text, int size, float maxWidth, char *out, size_t outSize)
{
    snprintf(out, outSize, "%s", text);
    if (MeasureUiText(out, size) <= maxWidth) return;
    int len = (int)strlen(text);
    if (len > (int)outSize - 4) len = (int)outSize - 4;
    for (; len > 0; len--) {
        while (len > 0 && (text[len] & 0xC0) == 0x80) len--;   // no partir una letra con tilde
        snprintf(out, outSize, "%.*s...", len, text);
        if (MeasureUiText(out, size) <= maxWidth) return;
    }
    snprintf(out, outSize, "...");
}

#define TOOLTIP_FONT 13

void UiDrawTooltip(const char *text, float x, float y)
{
    float w = MeasureUiText(text, TOOLTIP_FONT) + 16.0f, h = TOOLTIP_FONT + 12.0f;
    if (x + w > UiScreenWidth() - 4)  x = UiScreenWidth() - 4 - w;
    if (y + h > UiScreenHeight() - 4) y = UiScreenHeight() - 4 - h;
    if (x < 4) x = 4;
    Rectangle box = { x, y, w, h };
    DrawRectangleRounded(box, 0.3f, 6, (Color){ 50, 52, 58, 240 });
    DrawRectangleRoundedLinesEx(box, 0.3f, 6, 1.0f, COL_PANEL_BORDER);   // se distingue también en oscuro
    DrawUiText(text, x + 8, y + 6, TOOLTIP_FONT, (Color){ 245, 245, 248, 255 });
}
