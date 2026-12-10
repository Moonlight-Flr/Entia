#include <stddef.h>
#include "placement.h"
#include "settings.h"
#include "palette.h"
#include "theme.h"

#define DRAG_THRESHOLD  4.0f    // píxeles que hay que mover para que cuente como arrastre

// ---------- Utilidades internas ----------

static float Clampf(float value, float lo, float hi)
{
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

// Tipo que se está colocando: el arrastrado o, si no, el elegido con un clic
static int CurrentIndex(const Placement *p)
{
    return p->dragging ? p->pressedIndex : p->armedIndex;
}

// Centro del símbolo para que quepa entero dentro de la hoja
// (si se suelta fuera, se lleva al punto más cercano dentro)
static Vector2 CenterInsidePage(ShapeType type, Vector2 world, Vector2 pageSize)
{
    // Con la rejilla activa (y sin Alt), el centro cae en un punto de la rejilla
    if (SettingsGet()->grid && !SettingsSnapOverride()) world = GridSnap(world);
    Vector2 size = ShapeDefaultSize(type);
    return (Vector2){
        Clampf(world.x, size.x / 2, pageSize.x - size.x / 2),
        Clampf(world.y, size.y / 2, pageSize.y - size.y / 2),
    };
}

static Vector2 MouseWorld(Rectangle canvas, const CanvasView *view)
{
    return GetScreenToWorld2D(GetMousePosition(), CanvasViewCamera(view, canvas));
}

static bool PlaceAtMouse(ShapeType type, Rectangle canvas, const CanvasView *view, Document *doc)
{
    Vector2 center = CenterInsidePage(type, MouseWorld(canvas, view), PageGetSize(doc->page));
    return DocAddShape(doc, type, center) != NULL;
}

static Rectangle BoundsAt(ShapeType type, Vector2 center)
{
    Vector2 size = ShapeDefaultSize(type);
    return (Rectangle){ center.x - size.x / 2, center.y - size.y / 2, size.x, size.y };
}

// ---------- Funciones públicas ----------

void PlacementInit(Placement *p)
{
    p->armedIndex   = -1;
    p->pressedIndex = -1;
    p->pressPos     = (Vector2){ 0, 0 };
    p->dragging     = false;
}

void PlacementCancel(Placement *p)
{
    PlacementInit(p);
}

bool PlacementIsArmed(const Placement *p)  { return p->armedIndex >= 0; }
bool PlacementIsActive(const Placement *p) { return CurrentIndex(p) >= 0; }

int PlacementHighlightIndex(const Placement *p)
{
    return (p->pressedIndex >= 0) ? p->pressedIndex : p->armedIndex;
}

const char *PlacementTypeName(const Placement *p)
{
    int index = CurrentIndex(p);
    return (index >= 0) ? ShapeTypeName(PaletteItemType(index)) : NULL;
}

bool PlacementUpdate(Placement *p, Rectangle panel, Rectangle canvas,
                     const CanvasView *view, Document *doc)
{
    Vector2 mouse      = GetMousePosition();
    bool    overCanvas = CheckCollisionPointRec(mouse, canvas);
    bool    placed     = false;

    // 1) Pulsar: en una fila del panel empieza un clic o un arrastre;
    //    en la hoja, coloca el símbolo elegido
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        int hit = PaletteHitTest(panel, mouse);
        if (hit >= 0 && PaletteItemIsShape(hit)) {
            p->pressedIndex = hit;
            p->pressPos     = mouse;
            p->dragging     = false;
        } else if (hit < 0 && p->armedIndex >= 0 && overCanvas) {
            placed = PlaceAtMouse(PaletteItemType(p->armedIndex), canvas, view, doc);
            p->armedIndex = -1;   // tras colocar, se vuelve al cursor normal
        }
    }

    // 2) Mantener pulsado y mover: pasa a ser un arrastre
    if (p->pressedIndex >= 0 && !p->dragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float dx = mouse.x - p->pressPos.x, dy = mouse.y - p->pressPos.y;
        if (dx * dx + dy * dy > DRAG_THRESHOLD * DRAG_THRESHOLD) p->dragging = true;
    }

    // 3) Soltar: termina el arrastre (coloca si está sobre la hoja) o completa el clic
    if (p->pressedIndex >= 0 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (p->dragging) {
            if (overCanvas)
                placed = PlaceAtMouse(PaletteItemType(p->pressedIndex), canvas, view, doc);
            p->armedIndex = -1;
        } else if (PaletteHitTest(panel, mouse) == p->pressedIndex) {
            // Clic en una fila: la elige (o la deselecciona si ya estaba elegida)
            p->armedIndex = (p->armedIndex == p->pressedIndex) ? -1 : p->pressedIndex;
        }
        p->pressedIndex = -1;
        p->dragging     = false;
    }

    return placed;
}

void PlacementDrawPreview(const Placement *p, Rectangle canvas,
                          const CanvasView *view, const Document *doc)
{
    int index = CurrentIndex(p);
    if (index < 0) return;

    ShapeType type  = PaletteItemType(index);
    Vector2   mouse = GetMousePosition();
    Color     fill   = Fade(COL_SHAPE_FILL, 0.6f);
    Color     stroke = Fade(COL_ACCENT, 0.8f);

    if (CheckCollisionPointRec(mouse, canvas)) {
        // Sobre la hoja: el símbolo a tamaño real, donde quedaría colocado
        Vector2 center = CenterInsidePage(type, MouseWorld(canvas, view), PageGetSize(doc->page));
        BeginScissorMode((int)canvas.x, (int)canvas.y, (int)canvas.width, (int)canvas.height);
        BeginMode2D(CanvasViewCamera(view, canvas));
            ShapeDrawGeometry(type, BoundsAt(type, center), 0.0f, 1.5f, fill, stroke);
        EndMode2D();
        EndScissorMode();
    } else if (p->dragging) {
        // Fuera de la hoja mientras se arrastra: una miniatura junto al cursor
        Vector2 size = ShapeDefaultSize(type);
        Rectangle r = { mouse.x + 10, mouse.y + 10, size.x * 0.4f, size.y * 0.4f };
        ShapeDrawGeometry(type, r, 0.0f, 1.0f, fill, stroke);
    }
}
