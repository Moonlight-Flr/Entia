#include "raylib.h"
#include "theme.h"
#include "layout.h"
#include "ui.h"
#include "page.h"
#include "canvas.h"

// Cambia el cursor del ratón solo cuando hace falta (no en cada fotograma)
static void SetCursorIfChanged(int cursor)
{
    static int current = MOUSE_CURSOR_DEFAULT;
    if (cursor != current) {
        SetMouseCursor(cursor);
        current = cursor;
    }
}

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Entia - Sin titulo");
    SetWindowMinSize(800, 500);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc no cierra la app

    int        panelW    = UI_PANEL_W;   // más adelante se podrá cambiar desde Opciones
    int        activeTab = 1;            // 0 = Archivo, 1 = Inicio, 2 = Opciones
    PageSize   page      = PAGE_A4;
    Tool       tool      = TOOL_SELECT;
    CanvasView view      = { 0 };

    // Al arrancar, la hoja entera se ajusta al espacio disponible
    Layout L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), panelW);
    CanvasViewFit(&view, L.canvas, PageGetSize(page));

    while (!WindowShouldClose())
    {
        // ===== 1) Calcular zonas =====
        L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), panelW);
        Vector2 pageSize = PageGetSize(page);
        Vector2 mouse    = GetMousePosition();
        bool    ctrl     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        // ===== 2) Entrada =====
        // Atajos de herramienta
        if (!ctrl && IsKeyPressed(KEY_H)) tool = TOOL_HAND;
        if (!ctrl && IsKeyPressed(KEY_C)) tool = TOOL_SELECT;

        // Ctrl+0: ajustar la hoja a la ventana
        if (ctrl && (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)))
            CanvasViewFit(&view, L.canvas, pageSize);

        // Control de zoom de la barra inferior
        ZoomControls zc = UiStatusZoomControls(L.statusBar);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if      (CheckCollisionPointRec(mouse, zc.minus)) CanvasViewZoomStep(&view, L.canvas, -1);
            else if (CheckCollisionPointRec(mouse, zc.plus))  CanvasViewZoomStep(&view, L.canvas, +1);
            else if (CheckCollisionPointRec(mouse, zc.label)) CanvasViewFit(&view, L.canvas, pageSize);
        }

        // Lienzo: rueda, touchpad y arrastre
        CanvasViewUpdate(&view, L.canvas, pageSize, tool);

        // Cursor: flechas de mover cuando se usa la mano o se arrastra
        bool overCanvas = CheckCollisionPointRec(mouse, L.canvas);
        SetCursorIfChanged((view.panning || (tool == TOOL_HAND && overCanvas))
                           ? MOUSE_CURSOR_RESIZE_ALL : MOUSE_CURSOR_DEFAULT);

        // ===== 3) Dibujar =====
        BeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            UiDrawTopBar(L.menuBar, L.ribbon, activeTab);
            UiDrawLeftPanel(L.leftPanel);
            UiDrawDocArea(L.docTabs, L.canvas, "Sin titulo", false);
            CanvasDraw(&view, L.canvas, page);
            UiDrawStatusBar(L.statusBar, CanvasViewZoomPercent(&view),
                            tool == TOOL_HAND ? "Herramienta: Mano (H)" : "Herramienta: Cursor (C)");
        EndDrawing();
    }

    CloseWindow();
    return 0;
}