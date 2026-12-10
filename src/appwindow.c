#include <stddef.h>
#include "appwindow.h"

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
