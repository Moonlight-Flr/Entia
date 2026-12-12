// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <string.h>
#include "canvas.h"
#include "fonts.h"
#include "theme.h"
#include "scroll.h"
#include "settings.h"
#include "gfx.h"
#include "uiscale.h"

#define ZOOM_MIN          0.10f
#define ZOOM_MAX          4.00f
#define FIT_RECT_MAX      2.00f   // "ajustar a la selección" no amplía más...
#define FIT_RECT_PADDING  60.0f   // ...y deja este margen (para los puntos de la selección)
#define FIT_PADDING       24.0f   // margen alrededor de la hoja al ajustar
#define SCROLL_STEP       60.0f   // píxeles de pantalla por "clic" de rueda
#define WHEEL_ZOOM_STEP   0.10f   // cada clic de Ctrl+rueda cambia el zoom un 10 %

// Niveles de zoom de los botones - y +
static const float ZOOM_PRESETS[] = { 0.10f, 0.25f, 0.50f, 0.75f, 1.00f,
                                      1.25f, 1.50f, 2.00f, 3.00f, 4.00f };
#define ZOOM_PRESET_COUNT ((int)(sizeof ZOOM_PRESETS / sizeof ZOOM_PRESETS[0]))

// ---------- Utilidades internas ----------

static float Clampf(float value, float lo, float hi)
{
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

static Vector2 AreaCenter(Rectangle a)
{
    return (Vector2){ a.x + a.width / 2.0f, a.y + a.height / 2.0f };
}

// Impide que la hoja se pierda de vista: el centro de la vista queda siempre sobre la hoja
static void ClampCenter(CanvasView *v, Vector2 pageSize)
{
    v->center.x = Clampf(v->center.x, 0.0f, pageSize.x);
    v->center.y = Clampf(v->center.y, 0.0f, pageSize.y);
}

// ---------- Funciones públicas ----------

Camera2D CanvasViewCamera(const CanvasView *v, Rectangle area)
{
    Camera2D cam = { 0 };
    cam.offset = AreaCenter(area);   // punto de la pantalla...
    cam.target = v->center;          // ...donde se ve este punto del lienzo
    cam.zoom   = v->zoom;
    return cam;
}

void CanvasViewFit(CanvasView *v, Rectangle area, Vector2 pageSize)
{
    float sx = (area.width  - 2.0f * FIT_PADDING) / pageSize.x;
    float sy = (area.height - 2.0f * FIT_PADDING) / pageSize.y;
    v->zoom    = Clampf((sx < sy) ? sx : sy, ZOOM_MIN, ZOOM_MAX);
    v->center  = (Vector2){ pageSize.x / 2.0f, pageSize.y / 2.0f };
    v->panning = false;
}

void CanvasViewFitRect(CanvasView *v, Rectangle area, Rectangle r)
{
    float w = fmaxf(r.width, 1.0f), h = fmaxf(r.height, 1.0f);
    float sx = (area.width  - 2.0f * FIT_RECT_PADDING) / w;
    float sy = (area.height - 2.0f * FIT_RECT_PADDING) / h;
    v->zoom    = Clampf((sx < sy) ? sx : sy, ZOOM_MIN, FIT_RECT_MAX);
    v->center  = (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
    v->panning = false;
}

// Cambia el zoom manteniendo fijo el punto de la pantalla indicado
static void CanvasViewZoomAt(CanvasView *v, Rectangle area, Vector2 screenPoint, float newZoom)
{
    newZoom = Clampf(newZoom, ZOOM_MIN, ZOOM_MAX);

    // Punto del lienzo que está bajo screenPoint antes del zoom...
    Vector2 world = GetScreenToWorld2D(screenPoint, CanvasViewCamera(v, area));

    // ...debe seguir bajo screenPoint después del zoom
    Vector2 c = AreaCenter(area);
    v->zoom     = newZoom;
    v->center.x = world.x - (screenPoint.x - c.x) / newZoom;
    v->center.y = world.y - (screenPoint.y - c.y) / newZoom;
}

void CanvasViewSetZoom(CanvasView *v, Rectangle area, float zoom)
{
    CanvasViewZoomAt(v, area, AreaCenter(area), zoom);
}

void CanvasViewZoomStep(CanvasView *v, Rectangle area, int direction)
{
    float target = v->zoom;

    if (direction > 0) {
        for (int i = 0; i < ZOOM_PRESET_COUNT; i++)
            if (ZOOM_PRESETS[i] > v->zoom + 0.001f) { target = ZOOM_PRESETS[i]; break; }
    } else {
        for (int i = ZOOM_PRESET_COUNT - 1; i >= 0; i--)
            if (ZOOM_PRESETS[i] < v->zoom - 0.001f) { target = ZOOM_PRESETS[i]; break; }
    }

    CanvasViewSetZoom(v, area, target);
}

void CanvasViewUpdate(CanvasView *v, Rectangle area, Vector2 pageSize, Tool tool)
{
    Vector2 mouse = GetMousePosition();
    bool overCanvas = CheckCollisionPointRec(mouse, area);

    // --- Rueda del ratón y touchpad (dos dedos) ---
    if (overCanvas) {
        Vector2 wheel = ScrollGetMove();
        bool ctrl  = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        bool shift = IsKeyDown(KEY_LEFT_SHIFT)   || IsKeyDown(KEY_RIGHT_SHIFT);

        if (ctrl) {
            // Ctrl + rueda (o pellizco en el touchpad): zoom hacia el cursor
            if (wheel.y != 0.0f) {
                float steps = Clampf(wheel.y, -3.0f, 3.0f);
                CanvasViewZoomAt(v, area, mouse, v->zoom * (1.0f + WHEEL_ZOOM_STEP * steps));
            }
        } else if (shift) {
            // Shift + rueda: desplazamiento horizontal
            v->center.x -= wheel.y * SCROLL_STEP / v->zoom;
        } else {
            // Rueda normal (vertical) y touchpad de dos dedos (vertical y horizontal)
            v->center.x -= wheel.x * SCROLL_STEP / v->zoom;
            v->center.y -= wheel.y * SCROLL_STEP / v->zoom;
        }
    }

    // --- Arrastrar el lienzo: botón central siempre, botón izquierdo con la mano ---
    if (overCanvas && (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) ||
                       (tool == TOOL_HAND && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))) {
        v->panning = true;
    }

    if (v->panning) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
            Vector2 d = GetMouseDelta();   // (en píxeles reales: se pasa a unidades de interfaz)
            v->center.x -= d.x / UiScale() / v->zoom;
            v->center.y -= d.y / UiScale() / v->zoom;
        } else {
            v->panning = false;
        }
    }

    ClampCenter(v, pageSize);
}

int CanvasViewZoomPercent(const CanvasView *v)
{
    return (int)(v->zoom * 100.0f + 0.5f);
}

void CanvasDrawConnection(const Document *doc, const Connection *c, float lineWidth, Color color)
{
    Vector2 center[CONN_PATH_MAX];
    int n = DocConnectionPath(doc, c, center);
    if (n < 2) return;

    if (c->doubleLine) {
        Vector2 left[CONN_SIDE_MAX], right[CONN_SIDE_MAX];
        int nl, nr;
        if (DocConnectionSidePaths(doc, c, left, &nl, right, &nr)) {
            if (c->arrow) {   // las dos líneas terminan donde tocan la punta de la flecha
                ConnectionClipToArrow(center[n - 2], center[n - 1], left,  nl);
                ConnectionClipToArrow(center[n - 2], center[n - 1], right, nr);
            }
            ConnectionDrawLines(left,  nl, lineWidth, color);
            ConnectionDrawLines(right, nr, lineWidth, color);
        }
    } else {
        ConnectionDrawLines(center, n, lineWidth, color);
    }

    if (c->arrow) ConnectionDrawArrowHead(center[n - 2], center[n - 1], lineWidth, color);
}

void CanvasDrawLabel(const Document *doc, const Connection *c, Color color)
{
    if (c->label[0] == '\0') return;

    TextLayout layout;
    if (!DocConnectionLabelLayout(doc, c, &layout)) return;

    char line[CONN_LABEL_MAX];
    for (int i = 0; i < layout.count; i++) {
        const TextLine *l = &layout.lines[i];
        memcpy(line, c->label + l->start, (size_t)l->length);
        line[l->length] = '\0';
        GfxText(line, l->x, l->y, layout.fontSize, layout.bold, color);
    }
}

void CanvasDrawDiagram(const Document *doc)
{
    // Conexiones (debajo de los símbolos)
    for (int i = 0; i < doc->connCount; i++)
        CanvasDrawConnection(doc, &doc->conns[i], 1.5f, COL_SHAPE_STROKE);

    // Símbolos, en orden (los últimos quedan encima)
    for (int i = 0; i < doc->count; i++)
        ShapeDraw(&doc->shapes[i]);

    // Etiquetas de las conexiones (encima de todo, para que siempre se lean)
    for (int i = 0; i < doc->connCount; i++)
        CanvasDrawLabel(doc, &doc->conns[i], COL_SHAPE_TEXT);
}

// Rejilla sobre la hoja: líneas suaves cada GRID_STEP_MM y algo más marcadas cada el doble.
// Si con el zoom actual quedarían demasiado juntas, solo se dibujan las marcadas (o ninguna)
static void CanvasDrawGrid(Vector2 page, float zoom)
{
    const Color minor = { 235, 238, 243, 255 }, major = { 218, 223, 231, 255 };
    float step = GridStep(), px = 1.0f / zoom;
    bool  showMinor = step * zoom >= 8.0f, showMajor = 2.0f * step * zoom >= 8.0f;
    if (!showMajor) return;

    for (int i = 1; i * step < page.x; i++) {
        bool isMajor = (i % 2 == 0);
        if (!isMajor && !showMinor) continue;
        DrawLineEx((Vector2){ i * step, 0 }, (Vector2){ i * step, page.y }, px, isMajor ? major : minor);
    }
    for (int i = 1; i * step < page.y; i++) {
        bool isMajor = (i % 2 == 0);
        if (!isMajor && !showMinor) continue;
        DrawLineEx((Vector2){ 0, i * step }, (Vector2){ page.x, i * step }, px, isMajor ? major : minor);
    }
}

void CanvasDraw(const CanvasView *v, Rectangle area, const Document *doc)
{
    Vector2 ps = PageGetSize(doc->page);
    Rectangle sheet = { 0.0f, 0.0f, ps.x, ps.y };
    float px = 1.0f / v->zoom;   // grosor de 1 píxel de pantalla, en unidades del lienzo

    // Todo lo que se dibuje fuera del área del lienzo se recorta
    UiBeginScissor(area);
    UiBeginCamera(CanvasViewCamera(v, area));

        // Hoja con sombra suave
        DrawRectangleRec((Rectangle){ 4 * px, 4 * px, ps.x, ps.y }, (Color){ 0, 0, 0, 30 });
        DrawRectangleRec(sheet, COL_PAGE);
        DrawRectangleLinesEx(sheet, px, COL_PANEL_BORDER);
        if (SettingsGet()->grid) CanvasDrawGrid(ps, v->zoom);   // solo en pantalla, nunca al exportar

        CanvasDrawDiagram(doc);

    UiEndCamera();
    UiEndScissor();
}
