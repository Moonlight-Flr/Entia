// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <string.h>
#include "recentmenu.h"
#include "recent.h"
#include "platform.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"
#include "scroll.h"
#include "uiscale.h"

#define MENU_W      440.0f
#define ROW_H        42.0f
#define FOOTER_H     30.0f
#define PAD           6.0f
#define NAME_FONT    13
#define FOLDER_FONT  11

// "C:\carpeta\Diagrama.entia" -> nombre "Diagrama" y carpeta "C:\carpeta"
static void SplitPath(const char *path, char *name, size_t nameSize, char *folder, size_t folderSize)
{
    const char *slash = NULL;
    for (const char *p = path; *p; p++) if (*p == '/' || *p == '\\') slash = p;
    const char *file = slash ? slash + 1 : path;
    snprintf(name, nameSize, "%s", file);
    size_t n = strlen(name);
    if (n > 6 && strcmp(name + n - 6, ".entia") == 0) name[n - 6] = '\0';
    int len = slash ? (int)(slash - path) : 0;
    snprintf(folder, folderSize, "%.*s", len, path);
}

int RecentMenuRun(Texture2D background, Rectangle button)
{
    int  count = RecentCount();
    if (count == 0) { UnloadTexture(background); return RECENT_MENU_NONE; }
    bool missing[RECENT_MAX];
    for (int i = 0; i < count; i++) missing[i] = !PlatformFileExists(RecentGet(i));

    int startW = GetScreenWidth(), startH = GetScreenHeight();
    int  result = RECENT_MENU_NONE, keyRow = -1;
    bool closing = false;   // ya se ha hecho clic: se espera a soltar el botón del ratón (si no,
                            // al soltarlo sobre "Recientes" la barra lo abriría otra vez)
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    while (!WindowShouldClose()) {
        if (GetScreenWidth() != startW || GetScreenHeight() != startH) break;   // ventana cambiada
        if (closing && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) break;
        if (!closing && IsKeyPressed(KEY_ESCAPE)) break;

        float w = MENU_W, h = PAD * 2 + count * ROW_H + FOOTER_H;
        float x = button.x, y = button.y + button.height + 4.0f;
        if (x + w > UiScreenWidth() - 6) x = UiScreenWidth() - 6 - w;
        if (x < 6) x = 6;
        Rectangle menu   = { x, y, w, h };
        Rectangle footer = { x + PAD, y + PAD + count * ROW_H + 4.0f, w - PAD * 2, FOOTER_H - 8.0f };

        Vector2 mouse = GetMousePosition();
        int over = -1;
        for (int i = 0; i < count; i++)
            if (CheckCollisionPointRec(mouse, (Rectangle){ x + PAD, y + PAD + i * ROW_H, w - PAD * 2, ROW_H }))
                over = i;
        bool overFooter = CheckCollisionPointRec(mouse, footer);
        if (over >= 0 || overFooter) keyRow = -1;   // el ratón manda

        // Teclado: flechas para moverse y Enter para abrir
        if (IsKeyPressed(KEY_DOWN)) keyRow = (keyRow + 1) % count;
        if (IsKeyPressed(KEY_UP))   keyRow = (keyRow <= 0) ? count - 1 : keyRow - 1;
        int lit = (keyRow >= 0) ? keyRow : over;
        if (!closing && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && lit >= 0) { result = lit; break; }

        if (!closing && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (over >= 0)        result = over;
            else if (overFooter)  result = RECENT_MENU_CLEAR;
            closing = true;   // clic fuera (o en el propio botón): se cierra al soltar
        }

        UiBeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            DrawTexturePro(background, (Rectangle){ 0, 0, (float)background.width, (float)background.height },
                           (Rectangle){ 0, 0, (float)UiScreenWidth(), (float)UiScreenHeight() },
                           (Vector2){ 0, 0 }, 0.0f, WHITE);
            DrawRectangleRounded(button, 0.12f, 6, Fade(COL_ACCENT, 0.16f));   // el botón, como pulsado
            for (int i = 1; i <= 4; i++)                     // sombra suave
                DrawRectangleRounded((Rectangle){ x - i + 2, y - i + 4, w + 2 * i - 4, h + 2 * i - 4 }, 0.06f, 6,
                                     (Color){ 0, 0, 0, 14 });
            UiDrawPanel(menu, COL_PANEL, COL_PANEL_BORDER, 6.0f);

            for (int i = 0; i < count; i++) {
                Rectangle row = { x + PAD, y + PAD + i * ROW_H, w - PAD * 2, ROW_H };
                if (i == lit) UiDrawPanel(row, COL_HOVER, BLANK, 4.0f);
                char name[300], folder[PLATFORM_PATH_MAX], shown[PLATFORM_PATH_MAX];
                SplitPath(RecentGet(i), name, sizeof name, folder, sizeof folder);
                if (missing[i]) {
                    char label[300];
                    snprintf(label, sizeof label, "%.200s  (ya no está)", name);
                    snprintf(name, sizeof name, "%s", label);
                }
                Color nameCol = missing[i] ? COL_DISABLED : COL_TEXT;
                UiEllipsize(name, NAME_FONT, row.width - 20, shown, sizeof shown);
                DrawUiText(shown, row.x + 10, row.y + 6, NAME_FONT, nameCol);
                UiEllipsize(folder, FOLDER_FONT, row.width - 20, shown, sizeof shown);
                DrawUiText(shown, row.x + 10, row.y + 24, FOLDER_FONT, missing[i] ? COL_DISABLED : COL_TEXT_MUTED);
            }
            float lineY = y + PAD + count * ROW_H + 1.5f;
            DrawLineEx((Vector2){ x + PAD, lineY }, (Vector2){ x + w - PAD, lineY }, 1.0f, COL_PANEL_BORDER);
            if (overFooter) UiDrawPanel(footer, COL_HOVER, BLANK, 4.0f);
            DrawUiText("Vaciar la lista", footer.x + 10, footer.y + (footer.height - 12) / 2, 12, COL_TEXT_MUTED);
            ScrollEndFrame();
        EndDrawing();
    }
    // Un fotograma más, para que el clic o la tecla que la ha cerrado (Esc, Enter) no le llegue
    // también al resto de Entia al volver
    UiBeginDrawing();
        DrawTexturePro(background, (Rectangle){ 0, 0, (float)background.width, (float)background.height },
                       (Rectangle){ 0, 0, (float)UiScreenWidth(), (float)UiScreenHeight() },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    EndDrawing();
    UnloadTexture(background);
    return result;
}
