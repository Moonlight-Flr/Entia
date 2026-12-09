#include "selectiontool.h"
#include "theme.h"

#define DRAG_THRESHOLD   4.0f   // píxeles de pantalla para que un clic pase a ser arrastre
#define SELECT_PADDING   4.0f   // separación del marco de selección (píxeles de pantalla)

// ---------- Utilidades internas ----------

static float Clampf(float value, float lo, float hi)
{
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

static bool MovedEnough(Vector2 a, Vector2 b)
{
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy > DRAG_THRESHOLD * DRAG_THRESHOLD;
}

// Rectángulo entre dos esquinas cualesquiera
static Rectangle RectFromPoints(Vector2 a, Vector2 b)
{
    float x0 = (a.x < b.x) ? a.x : b.x, y0 = (a.y < b.y) ? a.y : b.y;
    float x1 = (a.x > b.x) ? a.x : b.x, y1 = (a.y > b.y) ? a.y : b.y;
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

static bool RectContains(Rectangle outer, Rectangle inner)
{
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width  <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

// ---------- Funciones públicas ----------

void SelectionToolInit(SelectionTool *t)
{
    t->mode               = SELECT_IDLE;
    t->pressScreen        = (Vector2){ 0, 0 };
    t->pressWorld         = (Vector2){ 0, 0 };
    t->pressedId          = -1;
    t->pressedWasSelected = false;
    t->additive           = false;
    t->groupStart         = (Rectangle){ 0, 0, 0, 0 };
    t->applied            = (Vector2){ 0, 0 };
}

bool SelectionToolIsMoving(const SelectionTool *t)
{
    return t->mode == SELECT_MOVING;
}

void SelectionToolUpdate(SelectionTool *t, Selection *sel, Document *doc,
                         Rectangle canvas, const CanvasView *view)
{
    Vector2 mouse = GetMousePosition();
    Vector2 world = GetScreenToWorld2D(mouse, CanvasViewCamera(view, canvas));
    bool    additive = IsKeyDown(KEY_LEFT_SHIFT)   || IsKeyDown(KEY_RIGHT_SHIFT) ||
                       IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    // ---- 1) Pulsar sobre el lienzo ----
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, canvas)) {
        int index = DocHitTest(doc, world);

        t->pressScreen = mouse;
        t->pressWorld  = world;
        t->additive    = additive;

        if (index >= 0) {
            int id = doc->shapes[index].id;
            t->pressedId          = id;
            t->pressedWasSelected = SelContains(sel, id);

            if (additive)                    SelToggle(sel, id);      // Shift/Ctrl: añadir o quitar
            else if (!t->pressedWasSelected) SelSetSingle(sel, id);   // clic normal: solo ese

            // Solo se puede arrastrar si el símbolo ha quedado seleccionado
            t->mode = SelContains(sel, id) ? SELECT_PENDING : SELECT_IDLE;
        } else {
            // Clic en vacío: empieza un recuadro de selección
            t->pressedId = -1;
            if (!additive) SelClear(sel);
            t->mode = SELECT_MARQUEE;
        }
    }

    // ---- 2) Mantener pulsado y mover ----
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        if (t->mode == SELECT_PENDING && MovedEnough(mouse, t->pressScreen)) {
            if (SelBounds(sel, doc, &t->groupStart)) {
                t->mode    = SELECT_MOVING;
                t->applied = (Vector2){ 0, 0 };
            }
        }

        if (t->mode == SELECT_MOVING) {
            // Desplazamiento deseado, limitado para que el grupo no salga de la hoja
            Vector2   page = PageGetSize(doc->page);
            Rectangle g    = t->groupStart;
            Vector2 wanted = {
                Clampf(world.x - t->pressWorld.x, -g.x, page.x - (g.x + g.width)),
                Clampf(world.y - t->pressWorld.y, -g.y, page.y - (g.y + g.height)),
            };
            SelMove(sel, doc, (Vector2){ wanted.x - t->applied.x, wanted.y - t->applied.y });
            t->applied = wanted;
        }
    }

    // ---- 3) Soltar ----
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && t->mode != SELECT_IDLE) {
        if (t->mode == SELECT_PENDING && !t->additive && t->pressedWasSelected) {
            // Clic (sin arrastrar) sobre uno de varios seleccionados: queda solo ese
            SelSetSingle(sel, t->pressedId);
        } else if (t->mode == SELECT_MARQUEE && MovedEnough(mouse, t->pressScreen)) {
            // Recuadro: se seleccionan los símbolos que quedan enteros dentro
            Rectangle box = RectFromPoints(t->pressWorld, world);
            for (int i = 0; i < doc->count; i++)
                if (RectContains(box, doc->shapes[i].bounds)) SelAdd(sel, doc->shapes[i].id);
        }
        t->mode = SELECT_IDLE;
    }
}

void SelectionToolDraw(const SelectionTool *t, const Selection *sel, const Document *doc,
                       Rectangle canvas, const CanvasView *view)
{
    float px = 1.0f / view->zoom;   // 1 píxel de pantalla en unidades del lienzo

    BeginScissorMode((int)canvas.x, (int)canvas.y, (int)canvas.width, (int)canvas.height);
    BeginMode2D(CanvasViewCamera(view, canvas));

        // Marco azul alrededor de cada símbolo seleccionado
        float pad = SELECT_PADDING * px;
        for (int i = 0; i < sel->count; i++) {
            int index = DocFindById(doc, sel->ids[i]);
            if (index < 0) continue;
            Rectangle b = doc->shapes[index].bounds;
            DrawRectangleLinesEx((Rectangle){ b.x - pad, b.y - pad, b.width + 2 * pad, b.height + 2 * pad },
                                 1.5f * px, COL_ACCENT);
        }

        // Recuadro de selección
        if (t->mode == SELECT_MARQUEE) {
            Vector2 world = GetScreenToWorld2D(GetMousePosition(), CanvasViewCamera(view, canvas));
            if (MovedEnough(GetMousePosition(), t->pressScreen)) {
                Rectangle box = RectFromPoints(t->pressWorld, world);
                DrawRectangleRec(box, Fade(COL_ACCENT, 0.10f));
                DrawRectangleLinesEx(box, px, COL_ACCENT);
            }
        }

    EndMode2D();
    EndScissorMode();
}
