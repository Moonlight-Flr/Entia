#include "raylib.h"
#include "theme.h"
#include "layout.h"
#include "ui.h"

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Entia - Sin titulo");
    SetWindowMinSize(800, 500);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc no cierra la app

    int panelW    = UI_PANEL_W;  // más adelante se podrá cambiar desde Opciones
    int activeTab = 1;           // 0 = Archivo, 1 = Inicio, 2 = Opciones

    while (!WindowShouldClose())
    {
        // 1) Calcular dónde va cada zona (cambia si se redimensiona la ventana)
        Layout L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), panelW);

        // 2) Dibujar
        BeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            UiDrawTopBar(L.menuBar, L.ribbon, activeTab);
            UiDrawLeftPanel(L.leftPanel);
            UiDrawDocArea(L.docTabs, L.canvas, "Sin titulo", false);
            UiDrawStatusBar(L.statusBar, 100);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}