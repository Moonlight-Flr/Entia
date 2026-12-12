#ifndef CANVAS_H
#define CANVAS_H

#include <stdbool.h>
#include "raylib.h"
#include "page.h"
#include "document.h"

// Herramienta activa del ratón sobre el lienzo
typedef enum { TOOL_SELECT, TOOL_HAND } Tool;

// Qué parte del lienzo se ve y con cuánto zoom
typedef struct {
    Vector2 center;   // punto del lienzo que se ve en el centro del área (unidades del lienzo)
    float   zoom;     // 1.0 = 100 %
    bool    panning;  // true mientras se arrastra el lienzo
} CanvasView;

// Ajusta el zoom para que la hoja entera quepa en el área y la centra
void     CanvasViewFit(CanvasView *v, Rectangle area, Vector2 pageSize);

// Igual, pero para una zona del diagrama (la selección): se centra y se amplía lo que quepa,
// sin pasar del 200 % (un símbolo solo no se ve enorme)
void     CanvasViewFitRect(CanvasView *v, Rectangle area, Rectangle r);

// Cambia el zoom manteniendo fijo el punto de la pantalla indicado
void     CanvasViewZoomAt(CanvasView *v, Rectangle area, Vector2 screenPoint, float newZoom);

// Fija un zoom concreto (1.0 = 100 %), centrado en el área. Se limita a 10 %-400 %
void     CanvasViewSetZoom(CanvasView *v, Rectangle area, float zoom);

// Salta al siguiente nivel de zoom predefinido (+1 acerca, -1 aleja)
void     CanvasViewZoomStep(CanvasView *v, Rectangle area, int direction);

// Procesa rueda, touchpad y arrastre sobre el lienzo
void     CanvasViewUpdate(CanvasView *v, Rectangle area, Vector2 pageSize, Tool tool);

// Zoom actual en porcentaje (para mostrarlo)
int      CanvasViewZoomPercent(const CanvasView *v);

// Cámara de raylib equivalente a la vista (para dibujar y convertir coordenadas)
Camera2D CanvasViewCamera(const CanvasView *v, Rectangle area);

// Dibuja una conexión con su estilo (línea simple o doble, flecha), ajustada a los símbolos
void     CanvasDrawConnection(const Document *doc, const Connection *c, float lineWidth, Color color);

// Dibuja la hoja y todos los símbolos del documento dentro del área
void     CanvasDraw(const CanvasView *v, Rectangle area, const Document *doc);

// Dibuja el diagrama en sí (conexiones, símbolos y etiquetas), en coordenadas de la hoja.
// Sin hoja, rejilla ni selección: es lo que se exporta
void CanvasDrawDiagram(const Document *doc);

// Dibuja la etiqueta de una conexión (si tiene texto)
void CanvasDrawLabel(const Document *doc, const Connection *c, Color color);

#endif
