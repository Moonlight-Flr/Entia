// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "appwindow.h"
#include "uiscale.h"

// ---------- Tamaño de la ventana y de la interfaz ----------
// Tamaño mínimo de la ventana: el mayor de estos dos (si los botones de arriba no caben, la
// barra se desplaza con la rueda o con sus flechas)
#define WINDOW_MIN_PX_W  960   // en píxeles reales...
#define WINDOW_MIN_PX_H  560
#define WINDOW_MIN_W     700   // ...y en unidades de interfaz (con la interfaz grande, algo más)
#define WINDOW_MIN_H     420
#define WINDOW_START_W  1280   // tamaño al abrir Entia (unidades de interfaz)
#define WINDOW_START_H   720
#define SCREEN_MIN_W    1100   // la interfaz no se amplía tanto que la pantalla entera tenga
#define SCREEN_MIN_H     600   // menos que esto (en una de 1920 × 1080, hasta 150 %)

static const int UI_STEPS[] = { 100, 125, 150, 175, 200 };   // tamaños de la interfaz (%)
#define UI_STEP_COUNT ((int)(sizeof UI_STEPS / sizeof UI_STEPS[0]))

// La escala más grande con la que en la pantalla sigue cabiendo una ventana cómoda
static float MaxUiScale(void)
{
    int   m = GetCurrentMonitor();
    float s = fminf((float)GetMonitorWidth(m) / SCREEN_MIN_W, (float)GetMonitorHeight(m) / SCREEN_MIN_H);
    return (s < UI_SCALE_MIN) ? UI_SCALE_MIN : (s > UI_SCALE_MAX) ? UI_SCALE_MAX : s;
}

// La escala que toca: la elegida en Opciones o la de Windows (0), sin pasar de lo que cabe
static float WantedUiScale(int percent)
{
    float want = (percent == 0) ? UiSystemScale() : percent / 100.0f;
    float max  = MaxUiScale();
    return (want > max) ? max : (want < UI_SCALE_MIN) ? UI_SCALE_MIN : want;
}

// Aplica la escala: letras, ratón y tamaño mínimo de la ventana (si queda más pequeña, crece)
static void ApplyUiScale(float scale)
{
    UiScaleSet(scale);
    int minW = (int)fmaxf(WINDOW_MIN_PX_W, WINDOW_MIN_W * scale + 0.5f);
    int minH = (int)fmaxf(WINDOW_MIN_PX_H, WINDOW_MIN_H * scale + 0.5f);
    SetWindowMinSize(minW, minH);
    if (!IsWindowMaximized() && (GetScreenWidth() < minW || GetScreenHeight() < minH))
        SetWindowSize(GetScreenWidth() < minW ? minW : GetScreenWidth(), GetScreenHeight() < minH ? minH : GetScreenHeight());
}

void AppWindowOpen(int uiScalePercent)
{
    // Se crea oculta: antes de mostrarla se ajusta a la escala de la interfaz y se centra
    // (así no se ve cambiar de tamaño)
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(WINDOW_START_W, WINDOW_START_H, "Entia - Sin título");

    float scale = WantedUiScale(uiScalePercent);
    ApplyUiScale(scale);
    int monitor = GetCurrentMonitor();
    int mw = GetMonitorWidth(monitor), mh = GetMonitorHeight(monitor);
    int w  = (int)(WINDOW_START_W * scale + 0.5f), h = (int)(WINDOW_START_H * scale + 0.5f);
    if (w > mw * 9 / 10)   w = mw * 9 / 10;
    if (h > mh * 85 / 100) h = mh * 85 / 100;
    SetWindowSize(w, h);
    Vector2 mp = GetMonitorPosition(monitor);
    SetWindowPosition((int)mp.x + (mw - w) / 2, (int)mp.y + (mh - h) / 2);
    ClearWindowState(FLAG_WINDOW_HIDDEN);

    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc no cierra la app
}

void AppWindowUpdateScale(int uiScalePercent)
{
    float want = WantedUiScale(uiScalePercent);
    if (fabsf(want - UiScale()) > 0.001f) ApplyUiScale(want);
}

int AppWindowNextUiStep(int direction)
{
    int current = (int)(UiScale() * 100.0f + 0.5f), max = (int)(MaxUiScale() * 100.0f + 0.5f);
    if (direction < 0) {
        for (int i = UI_STEP_COUNT - 1; i >= 0; i--) if (UI_STEPS[i] < current) return UI_STEPS[i];
    } else {
        for (int i = 0; i < UI_STEP_COUNT; i++) if (UI_STEPS[i] > current && UI_STEPS[i] <= max) return UI_STEPS[i];
    }
    return 0;
}

// ---------- Título y cursor ----------

void AppWindowSetTitle(const char *docName, bool dirty)
{
    static char current[320] = "";
    char title[320];
    snprintf(title, sizeof title, "Entia - %s%s", docName, dirty ? "*" : "");
    if (strcmp(title, current) != 0) {
        SetWindowTitle(title);
        snprintf(current, sizeof current, "%s", title);
    }
}

static int currentCursor = MOUSE_CURSOR_DEFAULT;

void AppWindowSetCursor(int cursor)
{
    if (cursor != currentCursor) {
        SetMouseCursor(cursor);
        currentCursor = cursor;
    }
}

void AppWindowCursorChanged(int cursor) { currentCursor = cursor; }

// ---------- Cerrar ----------

#if defined(PLATFORM_DESKTOP)
// En escritorio la ventana es de GLFW: basta con quitarle la marca de "cerrar"
#include "GLFW/glfw3.h"

void AppCancelClose(void)
{
    GLFWwindow *window = glfwGetCurrentContext();
    if (window != NULL) glfwSetWindowShouldClose(window, GLFW_FALSE);
}
#else
void AppCancelClose(void) { }
#endif
