#include "raylib.h"

int main(void)
{
    // Ventana redimensionable, con bordes suavizados (antialiasing)
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Entia - Sin titulo");
    SetWindowMinSize(800, 500);
    SetTargetFPS(60);

    // Por defecto raylib cierra la ventana con Esc; en un editor no queremos eso
    SetExitKey(KEY_NULL);

    // Bucle principal: se repite ~60 veces por segundo hasta cerrar la ventana
    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground((Color){ 230, 230, 230, 255 });   // gris claro
            DrawText("Hola, raylib funciona", 40, 40, 24, DARKGRAY);
            DrawRectangleLines(40, 100, 200, 100, BLACK);      // una "entidad"
        EndDrawing();
    }

    CloseWindow();
    return 0;
}