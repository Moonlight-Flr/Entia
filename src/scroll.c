// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stddef.h>
#include "scroll.h"

#if defined(PLATFORM_DESKTOP)
// En escritorio raylib usa GLFW para la ventana: se puede escuchar la rueda directamente
#include "GLFW/glfw3.h"

static Vector2         accumulated   = { 0.0f, 0.0f };
static GLFWscrollfun   raylibHandler = NULL;   // el de raylib, para que siga funcionando

static void OnScroll(GLFWwindow *window, double dx, double dy)
{
    accumulated.x += (float)dx;
    accumulated.y += (float)dy;
    if (raylibHandler != NULL) raylibHandler(window, dx, dy);
}

void ScrollInit(void)
{
    // Ventana de GLFW de raylib (es la que tiene el contexto activo tras InitWindow).
    // Ojo: GetWindowHandle() de raylib NO sirve aquí, en Windows devuelve la ventana nativa.
    GLFWwindow *window = glfwGetCurrentContext();
    if (window != NULL) raylibHandler = glfwSetScrollCallback(window, OnScroll);
}

Vector2 ScrollGetMove(void)
{
    return accumulated;
}

void ScrollEndFrame(void)
{
    accumulated = (Vector2){ 0.0f, 0.0f };
}

#else
// En otras plataformas se usa directamente lo que da raylib
void    ScrollInit(void)      { }
Vector2 ScrollGetMove(void)   { return GetMouseWheelMoveV(); }
void    ScrollEndFrame(void)  { }
#endif
