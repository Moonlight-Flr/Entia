#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"
#include "theme.h"
#include "layout.h"
#include "ui.h"
#include "page.h"
#include "canvas.h"
#include "textinput.h"
#include "fonts.h"
#include "document.h"
#include "palette.h"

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
    InitWindow(1280, 720, "Entia - Sin título");
    SetWindowMinSize(800, 500);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc no cierra la app
    FontsLoad();

    int        panelW    = UI_PANEL_W;   // más adelante se podrá cambiar desde Opciones
    int        activeTab = 1;            // 0 = Archivo, 1 = Inicio, 2 = Opciones
    Tool       tool      = TOOL_SELECT;
    CanvasView view      = { 0 };

    Document doc;
    DocInit(&doc, PAGE_A4);

    // --- PROVISIONAL: un ejemplo de cada símbolo para comprobar cómo se dibujan ---
    for (int i = 0; i < SHAPE_TYPE_COUNT; i++) {
        Vector2 pos = { 160.0f + (i % 4) * 260.0f, 200.0f + (i / 4) * 200.0f };
        DocAddShape(&doc, (ShapeType)i, pos);
    }
    doc.shapes[4].underline = UNDERLINE_SOLID;    // atributo -> clave primaria
    doc.shapes[5].underline = UNDERLINE_DASHED;   // multivalorado -> discriminador (solo para probar)

    // Campo para escribir el porcentaje de zoom (máx. 3 cifras, solo números)
    TextInput zoomInput = { 0 };
    zoomInput.maxLength  = 3;
    zoomInput.digitsOnly = true;

    // Al arrancar, la hoja entera se ajusta al espacio disponible
    Layout L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), panelW);
    CanvasViewFit(&view, L.canvas, PageGetSize(doc.page));

    while (!WindowShouldClose())
    {
        // ===== 1) Calcular zonas =====
        L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), panelW);
        Vector2      pageSize = PageGetSize(doc.page);
        Vector2      mouse    = GetMousePosition();
        bool         ctrl     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        ZoomControls zc       = UiStatusZoomControls(L.statusBar);

        // ¿Se está escribiendo en algún campo? Entonces los atajos de una letra no actúan
        bool typing = zoomInput.active;

        // ===== 2) Entrada =====
        // Escritura del porcentaje de zoom
        if (typing && TextInputUpdate(&zoomInput) == TEXTINPUT_CONFIRMED && zoomInput.length > 0)
            CanvasViewSetZoom(&view, L.canvas, (float)atoi(zoomInput.buffer) / 100.0f);

        // Atajos de herramienta
        if (!typing && !ctrl && IsKeyPressed(KEY_H)) tool = TOOL_HAND;
        if (!typing && !ctrl && IsKeyPressed(KEY_C)) tool = TOOL_SELECT;

        // Ctrl+0: ajustar la hoja a la ventana
        if (ctrl && (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)))
            CanvasViewFit(&view, L.canvas, pageSize);

        // Clics en el control de zoom de la barra inferior
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            // Clic fuera del porcentaje mientras se escribe: se cancela la edición
            if (zoomInput.active && !CheckCollisionPointRec(mouse, zc.label))
                TextInputCancel(&zoomInput);

            if      (CheckCollisionPointRec(mouse, zc.fit))   CanvasViewFit(&view, L.canvas, pageSize);
            else if (CheckCollisionPointRec(mouse, zc.minus)) CanvasViewZoomStep(&view, L.canvas, -1);
            else if (CheckCollisionPointRec(mouse, zc.plus))  CanvasViewZoomStep(&view, L.canvas, +1);
            else if (CheckCollisionPointRec(mouse, zc.label) && !zoomInput.active) {
                char current[8];
                snprintf(current, sizeof current, "%d", CanvasViewZoomPercent(&view));
                TextInputBegin(&zoomInput, current);
            }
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
            PaletteDraw(L.leftPanel, -1);
            UiDrawDocArea(L.docTabs, L.canvas, "Sin título", false);
            CanvasDraw(&view, L.canvas, &doc);
            UiDrawStatusBar(L.statusBar, CanvasViewZoomPercent(&view),
                            tool == TOOL_HAND ? "Herramienta: Mano (H)" : "Herramienta: Cursor (C)",
                            &zoomInput);
        EndDrawing();
    }

    DocFree(&doc);
    FontsUnload();
    CloseWindow();
    return 0;
}
