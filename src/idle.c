// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include "idle.h"
#include "raylib.h"
#include "scroll.h"

#if defined(PLATFORM_DESKTOP)
#include "GLFW/glfw3.h"
#endif

static Vector2 lastMouse    = { -1.0f, -1.0f };
static bool    lastFocused  = true;

bool IdleHadInput(void)
{
    bool    input = false;
    Vector2 m     = GetMousePosition();
    if (m.x != lastMouse.x || m.y != lastMouse.y) input = true;
    lastMouse = m;

    bool focused = IsWindowFocused();
    if (focused != lastFocused) input = true;
    lastFocused = focused;

    if (input) return true;
    for (int b = MOUSE_BUTTON_LEFT; b <= MOUSE_BUTTON_MIDDLE; b++)
        if (IsMouseButtonDown(b) || IsMouseButtonReleased(b)) return true;
    Vector2 wheel = ScrollGetMove();
    if (wheel.x != 0.0f || wheel.y != 0.0f) return true;
    if (IsWindowResized() || IsFileDropped()) return true;
    for (int k = KEY_SPACE; k <= KEY_KB_MENU; k++)   // (todas las teclas que conoce raylib)
        if (IsKeyDown(k) || IsKeyReleased(k)) return true;
    return false;
}

void IdleWait(double seconds)
{
    if (seconds <= 0.0) return;
#if defined(PLATFORM_DESKTOP)
    glfwWaitEventsTimeout(seconds);   // vuelve en cuanto llega un evento (lo procesa raylib)
#else
    WaitTime(seconds);
#endif
}
