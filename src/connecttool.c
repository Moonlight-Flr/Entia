// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stddef.h>
#include "connecttool.h"
#include "palette.h"
#include "theme.h"
#include "uiscale.h"

// ---------- Utilidades internas ----------

static Vector2 MouseWorld(Rectangle canvas, const CanvasView *view)
{
    return GetScreenToWorld2D(GetMousePosition(), CanvasViewCamera(view, canvas));
}

// Símbolo bajo el ratón (su identificador), o -1
static int ShapeUnderMouse(Rectangle canvas, const CanvasView *view, const Document *doc)
{
    if (!CheckCollisionPointRec(GetMousePosition(), canvas)) return -1;
    int index = DocHitTest(doc, MouseWorld(canvas, view));
    return (index >= 0) ? doc->shapes[index].id : -1;
}

static Vector2 ShapeCenter(const Shape *s)
{
    return (Vector2){ s->bounds.x + s->bounds.width / 2, s->bounds.y + s->bounds.height / 2 };
}

// Crea la conexión entre el primer símbolo y 'targetId'. Devuelve su identificador o -1
static int Connect(ConnectTool *t, Document *doc, int targetId)
{
    int created = -1;
    if (targetId >= 0 && targetId != t->sourceId) {
        Connection *c = DocAddConnection(doc, t->sourceId, targetId, PaletteItemConn(t->armedIndex));
        if (c != NULL) created = c->id;
    }
    t->sourceId        = -1;
    t->pressedOnSource = false;
    return created;
}

// ---------- Funciones públicas ----------

void ConnectToolInit(ConnectTool *t)
{
    t->armedIndex      = -1;
    t->sourceId        = -1;
    t->pressedOnSource = false;
}

void ConnectToolCancel(ConnectTool *t) { ConnectToolInit(t); }

void ConnectToolEscape(ConnectTool *t)
{
    if (t->sourceId >= 0) { t->sourceId = -1; t->pressedOnSource = false; }
    else                  ConnectToolCancel(t);
}

bool ConnectToolIsArmed(const ConnectTool *t)        { return t->armedIndex >= 0; }
bool ConnectToolHasSource(const ConnectTool *t)      { return t->sourceId >= 0; }
int  ConnectToolHighlightIndex(const ConnectTool *t) { return t->armedIndex; }

const char *ConnectToolKindName(const ConnectTool *t)
{
    return (t->armedIndex >= 0) ? ConnKindName(PaletteItemConn(t->armedIndex)) : NULL;
}

int ConnectToolUpdate(ConnectTool *t, Rectangle panel, Rectangle canvas,
                      const CanvasView *view, Document *doc)
{
    Vector2 mouse   = GetMousePosition();
    int     created = -1;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // Clic en una conexión del panel: la elige (o la deselecciona si ya lo estaba)
        int hit = PaletteHitTest(panel, mouse);
        if (hit >= 0 && !PaletteItemIsShape(hit)) {
            t->armedIndex = (t->armedIndex == hit) ? -1 : hit;
            t->sourceId   = -1;
            return -1;
        }

        if (t->armedIndex >= 0 && CheckCollisionPointRec(mouse, canvas)) {
            int target = ShapeUnderMouse(canvas, view, doc);
            if (t->sourceId < 0) {
                // Primer símbolo
                if (target >= 0) { t->sourceId = target; t->pressedOnSource = true; }
            } else if (target < 0) {
                // Clic en vacío con el primero ya elegido: se suelta el primero
                t->sourceId = -1;
            } else if (target != t->sourceId) {
                // Segundo símbolo
                created = Connect(t, doc, target);
            }
        }
    }

    // Arrastrar desde el primer símbolo y soltar sobre otro
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && t->pressedOnSource) {
        t->pressedOnSource = false;
        int target = ShapeUnderMouse(canvas, view, doc);
        if (target >= 0 && target != t->sourceId) created = Connect(t, doc, target);
    }

    // Si el primer símbolo ha desaparecido (por ejemplo, al deshacer), se suelta
    if (t->sourceId >= 0 && DocFindById(doc, t->sourceId) < 0) t->sourceId = -1;

    return created;
}

// Marco azul alrededor de un símbolo
static void DrawShapeHighlight(const Shape *s, float px)
{
    Rectangle b = ShapeVisualBounds(s);
    float pad = 3 * px;
    DrawRectangleLinesEx((Rectangle){ b.x - pad, b.y - pad, b.width + 2 * pad, b.height + 2 * pad },
                         2 * px, Fade(COL_ACCENT, 0.7f));
}

void ConnectToolDraw(const ConnectTool *t, Rectangle canvas, const CanvasView *view,
                     const Document *doc)
{
    if (t->armedIndex < 0) return;

    float px     = 1.0f / view->zoom;
    int   hover  = ShapeUnderMouse(canvas, view, doc);
    int   source = DocFindById(doc, t->sourceId);
    ConnKind kind = PaletteItemConn(t->armedIndex);

    UiBeginScissor(canvas);
    UiBeginCamera(CanvasViewCamera(view, canvas));

        int hoverIndex = DocFindById(doc, hover);
        if (hoverIndex >= 0 && hover != t->sourceId) DrawShapeHighlight(&doc->shapes[hoverIndex], px);

        if (source >= 0) {
            const Shape *from = &doc->shapes[source];
            DrawShapeHighlight(from, px);

            // Línea de vista previa: hasta el borde del símbolo de destino o hasta el ratón
            Vector2 end = MouseWorld(canvas, view);
            if (hoverIndex >= 0 && hover != t->sourceId) {
                const Shape *to = &doc->shapes[hoverIndex];
                end = ShapeBoundaryPoint(to, ShapeCenter(from));
            }
            Vector2 path[2] = { ShapeBoundaryPoint(from, end), end };
            ConnectionDrawPath(path, 2, kind == CONN_KIND_DOUBLE, kind == CONN_KIND_ARROW,
                               1.5f, Fade(COL_ACCENT, 0.8f));
        }

    UiEndCamera();
    UiEndScissor();
}
