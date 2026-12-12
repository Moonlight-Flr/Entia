// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include "choicemenu.h"
#include "ribbon.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"
#include "scroll.h"
#include "uiscale.h"

#define ROW_H      26.0f
#define PAD         4.0f
#define TEXT_FONT  12

static void DrawBackground(Texture2D background)
{
    DrawTexturePro(background, (Rectangle){ 0, 0, (float)background.width, (float)background.height },
                   (Rectangle){ 0, 0, (float)UiScreenWidth(), (float)UiScreenHeight() },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
}

int ChoiceMenuRun(Texture2D background, Rectangle box, const char *const *options, int count,
                  int selected, ChoiceAcceptFn accept, void *user)
{
    if (count <= 0) { UnloadTexture(background); return -1; }
    int  startW = GetScreenWidth(), startH = GetScreenHeight();
    int  result = -1, keyRow = -1;
    bool closing = false;   // se espera a soltar el botón del ratón (ver recentmenu.c)
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    float w = box.width;
    for (int i = 0; i < count; i++) {
        float tw = MeasureUiText(options[i], TEXT_FONT) + 34.0f;
        if (tw > w) w = tw;
    }

    while (!WindowShouldClose()) {
        if (GetScreenWidth() != startW || GetScreenHeight() != startH) break;   // ventana cambiada
        if (closing && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) break;
        if (!closing && IsKeyPressed(KEY_ESCAPE)) break;

        float h = PAD * 2 + count * ROW_H;
        float x = box.x, y = box.y + box.height + 3.0f;
        if (x + w > UiScreenWidth() - 6) x = UiScreenWidth() - 6 - w;
        if (x < 6) x = 6;
        Rectangle menu = { x, y, w, h };

        Vector2 mouse = GetMousePosition();
        int over = -1;
        for (int i = 0; i < count; i++)
            if (CheckCollisionPointRec(mouse, (Rectangle){ x + PAD, y + PAD + i * ROW_H, w - PAD * 2, ROW_H })) over = i;
        if (over >= 0) keyRow = -1;   // el ratón manda

        if (IsKeyPressed(KEY_DOWN)) keyRow = (keyRow + 1) % count;
        if (IsKeyPressed(KEY_UP))   keyRow = (keyRow <= 0) ? count - 1 : keyRow - 1;
        int lit = (keyRow >= 0) ? keyRow : over;

        int pick = -1;
        if (!closing && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && lit >= 0) pick = lit;
        if (!closing && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (over >= 0) pick = over;
            else           closing = true;   // clic fuera (o en la propia caja): se cierra sin cambiar
        }
        if (pick >= 0) {
            // Se pregunta a quien la usa (también si es la de ahora: puede querer decir "elegir
            // otro archivo"; y puede abrir una ventana)
            if (accept == NULL || accept(pick, user)) {
                result  = pick;
                closing = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
                if (!closing) break;   // (con Enter: ya está)
            }
            // Rechazada: sigue abierta. (Si se ha abierto una ventana, al volver puede que la
            // ventana de Entia haya cambiado de tamaño: el bucle lo mira arriba)
        }

        UiBeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            DrawBackground(background);
            RibbonDrawChoiceBox(box, (selected >= 0 && selected < count) ? options[selected] : "", true, false, true);
            for (int i = 1; i <= 4; i++)                     // sombra suave
                DrawRectangleRounded((Rectangle){ x - i + 2, y - i + 4, w + 2 * i - 4, h + 2 * i - 4 }, 0.08f, 6,
                                     (Color){ 0, 0, 0, 14 });
            UiDrawPanel(menu, COL_PANEL, COL_PANEL_BORDER, 6.0f);
            for (int i = 0; i < count; i++) {
                Rectangle row = { x + PAD, y + PAD + i * ROW_H, w - PAD * 2, ROW_H };
                if (i == lit) UiDrawPanel(row, COL_HOVER, BLANK, 4.0f);
                if (i == selected) {   // la elegida: una marca a la izquierda
                    float cx = row.x + 10.0f, cy = row.y + row.height / 2;
                    DrawLineEx((Vector2){ cx - 4, cy }, (Vector2){ cx - 1, cy + 3 }, 1.6f, COL_ACCENT);
                    DrawLineEx((Vector2){ cx - 1, cy + 3 }, (Vector2){ cx + 5, cy - 4 }, 1.6f, COL_ACCENT);
                }
                DrawUiText(options[i], row.x + 22.0f, row.y + (row.height - TEXT_FONT) / 2, TEXT_FONT,
                           i == selected ? COL_ACCENT : COL_TEXT);
            }
            ScrollEndFrame();
        EndDrawing();
    }
    // Un fotograma más, para que el clic o la tecla que la ha cerrado no le llegue también al
    // resto de Entia al volver
    UiBeginDrawing();
        DrawBackground(background);
    EndDrawing();
    UnloadTexture(background);
    return result;
}
