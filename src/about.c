// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <string.h>
#include "about.h"
#include "rlgl.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"
#include "scroll.h"
#include "version.h"
#include "licenses.h"
#include "extensions.h"
#include "uiscale.h"

#define BOX_W         560.0f    // página principal
#define LIC_MAX_W     720.0f    // página de licencias
#define PAD            24.0f
#define BTN_H          30.0f
#define BTN_GAP        10.0f
#define TEXT_FONT      12
#define LINE_H         17.0f
#define SCROLL_STEP    48.0f
#define MAX_LIC_LINES 700

typedef struct { const char *title, *detail; } Credit;

static const Credit CREDITS[] = {
    { "raylib 5.5  —  ventana, dibujo, teclado y ratón", COPYRIGHT_RAYLIB "  ·  Licencia zlib/libpng" },
    { "Inter  —  letra de la interfaz",                  COPYRIGHT_INTER  "  ·  SIL Open Font License 1.1" },
    { "Arimo  —  letra de los diagramas",                COPYRIGHT_ARIMO  "  ·  SIL Open Font License 1.1" },
};
#define CREDIT_COUNT ((int)(sizeof CREDITS / sizeof CREDITS[0]))

// ---------- Botones ----------

static bool Button(Rectangle r, const char *text, bool primary, Vector2 mouse, bool click)
{
    bool over = CheckCollisionPointRec(mouse, r);
    if (primary) UiDrawPanel(r, over ? Fade(COL_ACCENT, 0.85f) : COL_ACCENT, BLANK, 5.0f);
    else         UiDrawPanel(r, over ? COL_HOVER : COL_PANEL, COL_PANEL_BORDER, 5.0f);
    float w = MeasureUiText(text, 13);
    DrawUiText(text, r.x + (r.width - w) / 2, r.y + (r.height - 13) / 2, 13,
               primary ? (Color){ 255, 255, 255, 255 } : COL_TEXT);
    return over && click;
}

static float ButtonWidth(const char *text) { return MeasureUiText(text, 13) + 36.0f; }

// ---------- Página principal ----------

typedef enum { ABOUT_STAY, ABOUT_CLOSE, ABOUT_LICENSES, ABOUT_BACK } AboutResult;

static float CreditsHeight(float width)
{
    UiLine lines[6];
    float  h = 0.0f;
    for (int i = 0; i < CREDIT_COUNT; i++) {
        int n = UiWrapText(CREDITS[i].detail, TEXT_FONT, width, lines, 6);
        h += 19.0f + n * LINE_H + 10.0f;
    }
    return h;
}

// Una línea por extensión instalada: "Nombre versión (autor): descripción"
static void ExtensionLine(int i, char *out, size_t size)
{
    const EntiaExtension *e = ExtensionsGet(i);
    snprintf(out, size, "%s %s%s%s%s", e->name ? e->name : "?", e->version ? e->version : "",
             e->author ? " (" : "", e->author ? e->author : "", e->author ? ")" : "");
    if (e->description != NULL && e->description[0] != '\0') {
        size_t n = strlen(out);
        snprintf(out + n, size - n, ": %s", e->description);
    }
}

static float ExtensionsHeight(float width)
{
    if (ExtensionsCount() == 0) return 0.0f;
    UiLine lines[6];
    float  h = 26.0f;
    for (int i = 0; i < ExtensionsCount(); i++) {
        char text[400];
        ExtensionLine(i, text, sizeof text);
        h += UiWrapText(text, TEXT_FONT, width, lines, 6) * LINE_H + 6.0f;
    }
    return h + 6.0f;
}

static AboutResult MainPage(Vector2 mouse, bool click)
{
    float     inner = BOX_W - 2 * PAD;
    float     h     = PAD + 40 + 22 + 20 + 24 + 18 + 26 + CreditsHeight(inner) + ExtensionsHeight(inner) + 12 + BTN_H + PAD;
    Rectangle box   = { (UiScreenWidth() - BOX_W) / 2, (UiScreenHeight() - h) / 2, BOX_W, h };
    if (click && !CheckCollisionPointRec(mouse, box)) return ABOUT_CLOSE;   // clic fuera

    UiDrawPanel(box, COL_PANEL, COL_PANEL_BORDER, 8.0f);
    float x = box.x + PAD, y = box.y + PAD;

    DrawUiText("Entia", x, y, 32, COL_TEXT);
    y += 40;
    DrawUiText("Editor de diagramas entidad-relación", x, y, 14, COL_TEXT_MUTED);
    y += 22;
    DrawUiText("Versión " ENTIA_VERSION "   ·   Autor: " ENTIA_AUTHOR, x, y, 13, COL_TEXT);
    y += 20;
    DrawUiText(ENTIA_COPYRIGHT "   ·   Licencia " ENTIA_LICENSE " (software libre)", x, y, 12, COL_TEXT_MUTED);
    y += 24;
    DrawLineEx((Vector2){ x, y + 6 }, (Vector2){ x + inner, y + 6 }, 1.0f, COL_PANEL_BORDER);
    y += 18;
    DrawUiText("Hecho con", x, y, 13, COL_ACCENT);
    y += 26;

    UiLine lines[6];
    for (int i = 0; i < CREDIT_COUNT; i++) {
        DrawUiText(CREDITS[i].title, x, y, 13, COL_TEXT);
        y += 19;
        int n = UiWrapText(CREDITS[i].detail, TEXT_FONT, inner, lines, 6);
        for (int k = 0; k < n && k < 6; k++) UiDrawLine(lines[k], x, y + k * LINE_H, TEXT_FONT, COL_TEXT_MUTED);
        y += n * LINE_H + 10;
    }

    // Extensiones instaladas (si hay): que se sepa que Entia lleva algo añadido
    if (ExtensionsCount() > 0) {
        DrawUiText("Extensiones instaladas", x, y, 13, COL_ACCENT);
        y += 26;
        for (int i = 0; i < ExtensionsCount(); i++) {
            char text[400];
            ExtensionLine(i, text, sizeof text);
            int n = UiWrapText(text, TEXT_FONT, inner, lines, 6);
            for (int k = 0; k < n && k < 6; k++) UiDrawLine(lines[k], x, y + k * LINE_H, TEXT_FONT, COL_TEXT_MUTED);
            y += n * LINE_H + 6;
        }
    }

    float     by  = box.y + box.height - PAD - BTN_H;
    float     okW = ButtonWidth("Aceptar"), licW = ButtonWidth("Licencias");
    Rectangle ok  = { box.x + box.width - PAD - okW, by, okW, BTN_H };
    Rectangle lic = { ok.x - BTN_GAP - licW, by, licW, BTN_H };
    if (Button(ok, "Aceptar", true, mouse, click))     return ABOUT_CLOSE;
    if (Button(lic, "Licencias", false, mouse, click)) return ABOUT_LICENSES;
    return ABOUT_STAY;
}

// ---------- Página de licencias ----------

typedef struct { UiLine line; bool title; } LicLine;

static LicLine licLines[MAX_LIC_LINES];
static int     licCount = 0;
static float   licWidth = -1.0f;   // ancho con el que se partieron las líneas

static void WrapLicenses(float width)
{
    if (width == licWidth) return;
    licWidth = width;
    licCount = 0;
    UiLine tmp[64];
    for (int i = 0; i < LICENSE_PARAGRAPH_COUNT; i++) {
        const char *p     = LICENSE_PARAGRAPHS[i];
        bool        title = (p[0] == '#' && p[1] == ' ');
        if (title) p += 2;
        int n = UiWrapText(p, title ? 14 : TEXT_FONT, width, tmp, 64);
        for (int k = 0; k < n && k < 64 && licCount < MAX_LIC_LINES; k++)
            licLines[licCount++] = (LicLine){ tmp[k], title };
    }
}

static float Clampf(float v, float lo, float hi) { return (v < lo) ? lo : (v > hi) ? hi : v; }

static AboutResult LicensePage(Vector2 mouse, bool click, float *scroll)
{
    float     w   = (UiScreenWidth() - 80.0f < LIC_MAX_W) ? UiScreenWidth() - 80.0f : LIC_MAX_W;
    float     h   = UiScreenHeight() - 80.0f;
    Rectangle box = { (UiScreenWidth() - w) / 2, 40.0f, w, h };
    if (click && !CheckCollisionPointRec(mouse, box)) return ABOUT_CLOSE;

    UiDrawPanel(box, COL_PANEL, COL_PANEL_BORDER, 8.0f);
    DrawUiText("Licencias", box.x + PAD, box.y + 18, 18, COL_TEXT);

    // Texto con desplazamiento (rueda, Re Pág / Av Pág, Inicio / Fin)
    Rectangle text = { box.x + PAD, box.y + 54, box.width - 2 * PAD - 8, box.height - 54 - PAD - BTN_H - 14 };
    WrapLicenses(text.width);
    float total = licCount * LINE_H;
    float max   = (total > text.height) ? total - text.height : 0.0f;
    float move  = -ScrollGetMove().y * SCROLL_STEP;
    if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressedRepeat(KEY_PAGE_DOWN)) move += text.height - LINE_H;
    if (IsKeyPressed(KEY_PAGE_UP)   || IsKeyPressedRepeat(KEY_PAGE_UP))   move -= text.height - LINE_H;
    if (IsKeyPressed(KEY_DOWN)      || IsKeyPressedRepeat(KEY_DOWN))      move += LINE_H * 3;
    if (IsKeyPressed(KEY_UP)        || IsKeyPressedRepeat(KEY_UP))        move -= LINE_H * 3;
    if (IsKeyPressed(KEY_HOME)) move = -total;
    if (IsKeyPressed(KEY_END))  move = total;
    *scroll = Clampf(*scroll + move, 0.0f, max);

    DrawLineEx((Vector2){ text.x, text.y - 6 }, (Vector2){ text.x + text.width, text.y - 6 }, 1.0f, COL_PANEL_BORDER);
    UiBeginScissor((Rectangle){ text.x, text.y, text.width + 8, text.height });
    int first = (int)(*scroll / LINE_H);
    for (int i = first; i < licCount; i++) {
        float y = text.y + i * LINE_H - *scroll;
        if (y > text.y + text.height) break;
        if (licLines[i].title) UiDrawLine(licLines[i].line, text.x, y, 14, COL_ACCENT);
        else                   UiDrawLine(licLines[i].line, text.x, y + 1, TEXT_FONT, COL_TEXT);
    }
    UiEndScissor();
    if (max > 0.0f) {
        float barH = text.height * (text.height / total);
        float barY = text.y + (text.height - barH) * (*scroll / max);
        UiDrawPanel((Rectangle){ text.x + text.width + 5, barY, 3, barH }, COL_PANEL_BORDER, BLANK, 1.5f);
    }
    DrawLineEx((Vector2){ text.x, text.y + text.height + 6 }, (Vector2){ text.x + text.width, text.y + text.height + 6 },
               1.0f, COL_PANEL_BORDER);

    float     by    = box.y + box.height - PAD - BTN_H;
    float     okW   = ButtonWidth("Aceptar"), backW = ButtonWidth("Volver");
    Rectangle ok    = { box.x + box.width - PAD - okW, by, okW, BTN_H };
    Rectangle back  = { ok.x - BTN_GAP - backW, by, backW, BTN_H };
    if (Button(ok, "Aceptar", true, mouse, click))  return ABOUT_CLOSE;
    if (Button(back, "Volver", false, mouse, click)) return ABOUT_BACK;
    return ABOUT_STAY;
}

// ---------- Funciones públicas ----------

Texture2D AboutCaptureBackground(void)
{
    // Se leen los píxeles reales de la ventana (GetRenderWidth/Height). LoadImageFromScreen() no
    // sirve: los multiplica por la escala de Windows (125 %, 150 %...), lee más de lo que hay y
    // la imagen de fondo salía encogida y corrida a una esquina, con partes negras
    // Antes, se dibuja lo que quede pendiente (lo último del fotograma, como la barra de estado,
    // aún no está en la ventana)
    rlDrawRenderBatchActive();
    int   w   = GetRenderWidth(), h = GetRenderHeight();
    Image img = { rlReadScreenPixels(w, h), w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

void AboutRun(Texture2D background)
{
    bool  licenses = false;
    float scroll   = 0.0f;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    while (!WindowShouldClose()) {
        Vector2 mouse = GetMousePosition();
        bool    click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (IsKeyPressed(KEY_ESCAPE)) break;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) break;

        UiBeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            // Lo que había detrás, oscurecido (ajustado al tamaño actual de la ventana)
            DrawTexturePro(background, (Rectangle){ 0, 0, (float)background.width, (float)background.height },
                           (Rectangle){ 0, 0, (float)UiScreenWidth(), (float)UiScreenHeight() },
                           (Vector2){ 0, 0 }, 0.0f, WHITE);
            DrawRectangleRec((Rectangle){ 0, 0, UiScreenWidth(), UiScreenHeight() }, (Color){ 0, 0, 0, 110 });

            AboutResult r = licenses ? LicensePage(mouse, click, &scroll) : MainPage(mouse, click);
            ScrollEndFrame();
        EndDrawing();

        if (r == ABOUT_CLOSE) break;
        if (r == ABOUT_LICENSES) { licenses = true;  scroll = 0.0f; }
        if (r == ABOUT_BACK)     { licenses = false; }
    }
    // Un fotograma más, para que el clic o la tecla que la ha cerrado (Esc, Enter) no le llegue
    // también al resto de Entia al volver
    UiBeginDrawing();
        DrawTexturePro(background, (Rectangle){ 0, 0, (float)background.width, (float)background.height },
                       (Rectangle){ 0, 0, (float)UiScreenWidth(), (float)UiScreenHeight() },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    EndDrawing();
    UnloadTexture(background);
}
