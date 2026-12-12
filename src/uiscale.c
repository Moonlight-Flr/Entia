// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include "uiscale.h"
#include "rlgl.h"
#include "raymath.h"

static float scale = 1.0f;

float UiScale(void) { return scale; }

void UiScaleSet(float s)
{
    if (s < UI_SCALE_MIN) s = UI_SCALE_MIN;
    if (s > UI_SCALE_MAX) s = UI_SCALE_MAX;
    scale = s;
    SetMouseScale(1.0f / s, 1.0f / s);
}

float UiSystemScale(void)
{
    Vector2 dpi = GetWindowScaleDPI();
    float   s   = (dpi.x > 0.0f) ? dpi.x : 1.0f;
    return roundf(s * 20.0f) / 20.0f;   // de 5 en 5 % (125 %, 150 %...)
}

// La ampliación de la interfaz, encima de lo que haya (identidad)
static void ApplyScale(void)
{
    rlLoadIdentity();
    rlScalef(scale, scale, 1.0f);
}

void UiBeginDrawing(void)
{
    BeginDrawing();
    ApplyScale();
}

float UiScreenWidth(void)  { return (float)GetScreenWidth()  / scale; }
float UiScreenHeight(void) { return (float)GetScreenHeight() / scale; }

void UiBeginScissor(Rectangle r)
{
    // El recorte va en píxeles reales: se redondea hacia fuera para no comerse el borde
    float x0 = floorf(r.x * scale), y0 = floorf(r.y * scale);
    float x1 = ceilf((r.x + r.width) * scale), y1 = ceilf((r.y + r.height) * scale);
    BeginScissorMode((int)x0, (int)y0, (int)(x1 - x0), (int)(y1 - y0));
}

void UiEndScissor(void)
{
    EndScissorMode();
}

void UiBeginCamera(Camera2D camera)
{
    // Como BeginMode2D, pero con la ampliación de la interfaz después de la cámara
    rlDrawRenderBatchActive();
    ApplyScale();
    rlMultMatrixf(MatrixToFloat(GetCameraMatrix2D(camera)));
}

void UiEndCamera(void)
{
    rlDrawRenderBatchActive();
    ApplyScale();
}
