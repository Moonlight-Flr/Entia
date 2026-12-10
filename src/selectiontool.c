#include <stddef.h>
#include <math.h>
#include "selectiontool.h"
#include "theme.h"
#include "gfx.h"
#include "settings.h"

#define DRAG_THRESHOLD    4.0f    // píxeles de pantalla para que un clic pase a ser arrastre
#define SELECT_PADDING    4.0f    // separación del marco de selección (píxeles de pantalla)
#define HANDLE_SIZE       8.0f    // lado de los puntos de redimensionado (píxeles de pantalla)
#define HANDLE_HIT        7.0f    // distancia para "atrapar" un punto (píxeles de pantalla)
#define ROTATE_DISTANCE  24.0f    // distancia del punto de rotación al símbolo (píxeles)
#define ROTATE_SNAP      15.0f    // con Shift, la rotación salta de 15 en 15 grados
#define MIN_SIZE         20.0f    // tamaño mínimo de un símbolo (unidades del lienzo)
#define CONN_HIT          6.0f    // distancia para "atrapar" una conexión (píxeles de pantalla)
#define SNAP_DISTANCE     8.0f    // "imán" a horizontal/vertical (píxeles de pantalla)
#define END_RADIUS        5.0f    // radio de los puntos de los extremos (píxeles de pantalla)
#define DOUBLE_CLICK      0.4     // segundos entre dos clics para que cuenten como doble clic
#define DEG2RAD_F         0.0174532925f
#define RAD2DEG_F        57.2957795f

#define HANDLE_COUNT      8
#define HANDLE_ROTATE   100       // identificador del punto de rotación

// Posición relativa de cada punto: esquinas y centros de los lados
//   0 arriba-izq · 1 arriba · 2 arriba-der · 3 derecha · 4 abajo-der · 5 abajo · 6 abajo-izq · 7 izquierda
static const int HANDLE_X[HANDLE_COUNT] = { -1, 0, 1, 1, 1, 0, -1, -1 };
static const int HANDLE_Y[HANDLE_COUNT] = { -1, -1, -1, 0, 1, 1, 1, 0 };

// ---------- Utilidades internas ----------

static float Clampf(float value, float lo, float hi)
{
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

static float MaxF(float a, float b) { return (a > b) ? a : b; }

static bool MovedEnough(Vector2 a, Vector2 b)
{
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy > DRAG_THRESHOLD * DRAG_THRESHOLD;
}

static float Distance(Vector2 a, Vector2 b)
{
    float dx = a.x - b.x, dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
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

static Vector2 RectCenter(Rectangle r)
{
    return (Vector2){ r.x + r.width / 2, r.y + r.height / 2 };
}

// Gira un vector 'degrees' grados
static Vector2 Rotate(Vector2 v, float degrees)
{
    float c = cosf(degrees * DEG2RAD_F), s = sinf(degrees * DEG2RAD_F);
    return (Vector2){ v.x * c - v.y * s, v.x * s + v.y * c };
}

// El símbolo seleccionado si hay exactamente uno (los puntos solo aparecen entonces)
static Shape *SingleSelected(const Selection *sel, const Document *doc)
{
    if (sel->count != 1) return NULL;
    int index = DocFindById(doc, sel->ids[0]);
    return (index >= 0) ? &doc->shapes[index] : NULL;
}

// La conexión seleccionada si hay exactamente una (y nada más seleccionado)
static Connection *SingleConnection(const Selection *sel, const Document *doc)
{
    if (sel->count != 1) return NULL;
    int index = DocFindConnectionById(doc, sel->ids[0]);
    return (index >= 0) ? &doc->conns[index] : NULL;
}

// Punto de doblez bajo el ratón, o -1
static int BendUnderMouse(const Connection *c, Camera2D cam)
{
    Vector2 mouse = GetMousePosition();
    for (int i = c->pointCount - 1; i >= 0; i--)
        if (Distance(GetWorldToScreen2D(c->points[i], cam), mouse) <= HANDLE_HIT) return i;
    return -1;
}

// Puntos medios de los tramos (para crear dobleces). Solo en tramos bastante largos en
// pantalla; los demás quedan en (NAN) y no se dibujan ni se pueden pulsar
#define MID_MIN_SCREEN 28.0f
static int SegmentMidpoints(const Connection *c, const Document *doc, Camera2D cam,
                            Vector2 mids[CONN_PATH_MAX], bool usable[CONN_PATH_MAX])
{
    Vector2 path[CONN_PATH_MAX];
    int n = DocConnectionPath(doc, c, path);
    for (int i = 0; i + 1 < n; i++) {
        mids[i]   = (Vector2){ (path[i].x + path[i + 1].x) / 2, (path[i].y + path[i + 1].y) / 2 };
        usable[i] = Distance(GetWorldToScreen2D(path[i], cam), GetWorldToScreen2D(path[i + 1], cam))
                    >= MID_MIN_SCREEN;
    }
    return (n >= 2) ? n - 1 : 0;
}

// Punto medio bajo el ratón (índice del tramo), o -1
static int MidpointUnderMouse(const Connection *c, const Document *doc, Camera2D cam)
{
    Vector2 mids[CONN_PATH_MAX];
    bool    usable[CONN_PATH_MAX];
    int     n = SegmentMidpoints(c, doc, cam, mids, usable);
    for (int i = 0; i < n; i++)
        if (usable[i] && Distance(GetWorldToScreen2D(mids[i], cam), GetMousePosition()) <= HANDLE_HIT)
            return i;
    return -1;
}

// Tramo del recorrido más cercano al punto
static int NearestSegment(const Vector2 *path, int n, Vector2 p)
{
    int   best = 0;
    float bestDistance = 1e30f;
    for (int i = 0; i + 1 < n; i++) {
        float d = PathDistance(&path[i], 2, p);
        if (d < bestDistance) { bestDistance = d; best = i; }
    }
    return best;
}

// Extremo de la conexión bajo el ratón (CONN_END_FROM / CONN_END_TO), o -1
static int EndpointUnderMouse(const Connection *c, const Document *doc, Camera2D cam)
{
    Vector2 path[CONN_PATH_MAX];
    int n = DocConnectionPath(doc, c, path);
    if (n < 2) return -1;

    Vector2 mouse = GetMousePosition();
    float   dFrom = Distance(GetWorldToScreen2D(path[0], cam), mouse);
    float   dTo   = Distance(GetWorldToScreen2D(path[n - 1], cam), mouse);
    if (dFrom > HANDLE_HIT && dTo > HANDLE_HIT) return -1;
    return (dFrom <= dTo) ? CONN_END_FROM : CONN_END_TO;
}

// ¿El ratón está sobre el recorrido de la conexión?
static bool OverConnection(const Connection *c, const Document *doc, Vector2 world, float px)
{
    Vector2 path[CONN_PATH_MAX];
    int n = DocConnectionPath(doc, c, path);
    return n >= 2 && PathDistance(path, n, world) <= CONN_HIT * px;
}

static Vector2 ClampToPage(Vector2 p, Vector2 page)
{
    return (Vector2){ Clampf(p.x, 0.0f, page.x), Clampf(p.y, 0.0f, page.y) };
}

// Posición en el lienzo de un punto de redimensionado (o del de rotación)
static Vector2 HandleWorld(const Shape *s, int handle, float px)
{
    Vector2 c  = RectCenter(s->bounds);
    float   hw = s->bounds.width / 2, hh = s->bounds.height / 2;
    Vector2 local;

    if (handle == HANDLE_ROTATE)
        local = (Vector2){ 0, -hh - ROTATE_DISTANCE * px };
    else
        local = (Vector2){ HANDLE_X[handle] * hw, HANDLE_Y[handle] * hh };

    Vector2 r = Rotate(local, s->rotation);
    return (Vector2){ c.x + r.x, c.y + r.y };
}

// Punto bajo el ratón: 0..7, HANDLE_ROTATE, o -1 si ninguno
static int HandleUnderMouse(const Shape *s, Camera2D cam, float px)
{
    Vector2 mouse = GetMousePosition();

    if (s->type == SHAPE_SPECIALIZATION &&
        Distance(GetWorldToScreen2D(HandleWorld(s, HANDLE_ROTATE, px), cam), mouse) <= HANDLE_HIT)
        return HANDLE_ROTATE;

    for (int h = 0; h < HANDLE_COUNT; h++)
        if (Distance(GetWorldToScreen2D(HandleWorld(s, h, px), cam), mouse) <= HANDLE_HIT)
            return h;
    return -1;
}

// Cursor de flechas según el punto (las esquinas opuestas comparten cursor)
static int HandleCursor(int handle)
{
    if (handle == HANDLE_ROTATE)  return MOUSE_CURSOR_POINTING_HAND;
    if (HANDLE_X[handle] == 0)    return MOUSE_CURSOR_RESIZE_NS;
    if (HANDLE_Y[handle] == 0)    return MOUSE_CURSOR_RESIZE_EW;
    return (HANDLE_X[handle] == HANDLE_Y[handle]) ? MOUSE_CURSOR_RESIZE_NWSE : MOUSE_CURSOR_RESIZE_NESW;
}

// Rectángulo intermedio entre a (f = 0) y b (f = 1)
static Rectangle LerpRect(Rectangle a, Rectangle b, float f)
{
    return (Rectangle){ a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f,
                        a.width + (b.width - a.width) * f, a.height + (b.height - a.height) * f };
}

static bool FitsInPage(const Shape *s, Vector2 page)
{
    return RectContains((Rectangle){ 0, 0, page.x, page.y }, ShapeVisualBounds(s));
}

// Un tamaño es válido si el símbolo queda dentro de la hoja y su texto cabe
// (con la letra mínima o con la suya, según "Reducir letra al encoger")
static bool SizeIsValid(const Shape *s, Vector2 page)
{
    return FitsInPage(s, page) && ShapeTextFits(s, s->bounds);
}

// Redimensiona según la posición del ratón. Esquinas: proporcional. Lados: solo esa medida.
// Con 'fromCenter' (Ctrl) el centro queda fijo y crecen los dos lados a la vez; si no, queda
// fijo el lado o la esquina opuesta. Todo se calcula en el sistema propio del símbolo (sin rotar)
static void ApplyResize(SelectionTool *t, Shape *s, Vector2 world, Vector2 page, bool fromCenter)
{
    Rectangle b0 = t->startBounds;
    Vector2   c0 = RectCenter(b0);
    float     w0 = b0.width, h0 = b0.height;
    int       hx = HANDLE_X[t->handle], hy = HANDLE_Y[t->handle];

    // Ratón en coordenadas locales y punto fijo (el opuesto, o el centro con Ctrl)
    Vector2 m = Rotate((Vector2){ world.x - c0.x, world.y - c0.y }, -s->rotation);
    Vector2 anchor = fromCenter ? (Vector2){ 0, 0 } : (Vector2){ -hx * w0 / 2, -hy * h0 / 2 };
    float   span   = fromCenter ? 2.0f : 1.0f;   // desde el centro, la medida es el doble

    float w = (hx != 0) ? (m.x - anchor.x) * hx * span : w0;
    float h = (hy != 0) ? (m.y - anchor.y) * hy * span : h0;

    if (hx != 0 && hy != 0) {
        // Esquina: misma escala en ancho y alto
        float scale = MaxF(w / w0, h / h0);
        scale = MaxF(scale, MaxF(MIN_SIZE / w0, MIN_SIZE / h0));
        w = w0 * scale;
        h = h0 * scale;
    } else {
        w = MaxF(w, MIN_SIZE);
        h = MaxF(h, MIN_SIZE);
    }

    // Nuevo centro: el mismo (Ctrl) o el punto fijo más media medida hacia el lado arrastrado
    Vector2 localCenter = {
        (hx != 0 && !fromCenter) ? anchor.x + hx * w / 2 : 0.0f,
        (hy != 0 && !fromCenter) ? anchor.y + hy * h / 2 : 0.0f,
    };
    Vector2   r        = Rotate(localCenter, s->rotation);
    Rectangle previous = s->bounds;
    Rectangle target   = { c0.x + r.x - w / 2, c0.y + r.y - h / 2, w, h };

    s->bounds = target;
    if (SizeIsValid(s, page)) return;

    // Se saldría de la hoja o el texto no cabría: se busca el tamaño más cercano al deseado
    // que todavía sea válido (búsqueda binaria). Así el símbolo se queda justo en el límite.
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 12; i++) {
        float mid = (lo + hi) / 2;
        s->bounds = LerpRect(previous, target, mid);
        if (SizeIsValid(s, page)) lo = mid; else hi = mid;
    }
    s->bounds = LerpRect(previous, target, lo);
}

static void ApplyRotation(Shape *s, Vector2 world, bool snap, Vector2 page)
{
    Vector2 c = RectCenter(s->bounds);
    // El punto de rotación está "arriba" (−90°) cuando la rotación es 0
    float angle = atan2f(world.y - c.y, world.x - c.x) * RAD2DEG_F + 90.0f;
    if (snap) angle = roundf(angle / ROTATE_SNAP) * ROTATE_SNAP;
    while (angle < 0.0f)    angle += 360.0f;
    while (angle >= 360.0f) angle -= 360.0f;

    float previous = s->rotation;
    s->rotation = angle;
    if (!FitsInPage(s, page)) s->rotation = previous;
}

// ---------- Guías de alineación (imán al mover) ----------

// Posible ajuste en un eje: cuánto mover y entre qué dos cajas se dibuja la guía
typedef struct {
    float     delta;      // desplazamiento que deja alineados los dos puntos
    float     distance;   // |delta|: gana el más pequeño
    Rectangle moving;     // caja del que se mueve (antes del ajuste)
    Rectangle target;     // caja de referencia
} SnapCandidate;

static Rectangle PointRect(Vector2 p) { return (Rectangle){ p.x, p.y, 0, 0 }; }

static void Consider(SnapCandidate *best, float delta, Rectangle moving, Rectangle target)
{
    float d = fabsf(delta);
    if (d < best->distance) {
        best->delta = delta; best->distance = d; best->moving = moving; best->target = target;
    }
}

// Ajusta el desplazamiento del grupo para alinear centros con otros símbolos, o para dejar
// rectas (horizontales o verticales) las conexiones que salen del grupo. Prepara las guías
static void SnapGroupMove(SelectionTool *t, const Selection *sel, const Document *doc,
                          Vector2 *wanted, float snap, Rectangle g, Vector2 page)
{
    t->guideOn[0] = t->guideOn[1] = false;
    if (snap <= 0.0f) return;

    Vector2       shift = { wanted->x - t->applied.x, wanted->y - t->applied.y };
    SnapCandidate best[2];
    for (int axis = 0; axis < 2; axis++)
        best[axis] = (SnapCandidate){ .delta = 0.0f, .distance = snap };

    // Centros de los símbolos que se mueven frente a los que se quedan quietos
    for (int i = 0; i < doc->count; i++) {
        const Shape *s = &doc->shapes[i];
        if (!SelContains(sel, s->id)) continue;
        Rectangle sb = ShapeVisualBounds(s);
        sb.x += shift.x; sb.y += shift.y;
        Vector2 sc = RectCenter(sb);

        for (int j = 0; j < doc->count; j++) {
            const Shape *o = &doc->shapes[j];
            if (SelContains(sel, o->id)) continue;
            Rectangle ob = ShapeVisualBounds(o);
            Vector2   oc = RectCenter(ob);
            Consider(&best[0], oc.x - sc.x, sb, ob);
            Consider(&best[1], oc.y - sc.y, sb, ob);
        }
    }

    // Conexiones con un solo extremo en el grupo: que su primer tramo quede recto
    for (int i = 0; i < doc->connCount; i++) {
        const Connection *c = &doc->conns[i];
        bool fromSel = SelContains(sel, c->fromId), toSel = SelContains(sel, c->toId);
        if (fromSel == toSel) continue;

        Vector2 p, q;
        if (!DocConnectionEndControl(doc, c, fromSel ? CONN_END_FROM : CONN_END_TO, &p, &q)) continue;
        p.x += shift.x; p.y += shift.y;
        Consider(&best[0], q.x - p.x, PointRect(p), PointRect(q));
        Consider(&best[1], q.y - p.y, PointRect(p), PointRect(q));
    }

    Vector2 before = *wanted;
    if (best[0].distance < snap) wanted->x += best[0].delta;
    if (best[1].distance < snap) wanted->y += best[1].delta;
    wanted->x = Clampf(wanted->x, -g.x, page.x - (g.x + g.width));
    wanted->y = Clampf(wanted->y, -g.y, page.y - (g.y + g.height));

    // Guías: una línea que recorre las dos cajas, ya alineadas
    for (int axis = 0; axis < 2; axis++) {
        if (best[axis].distance >= snap) continue;
        float     applied = (axis == 0) ? wanted->x - before.x : wanted->y - before.y;
        if (fabsf(applied - best[axis].delta) > 0.01f) continue;   // la hoja impidió el ajuste
        Rectangle m = best[axis].moving, o = best[axis].target;
        m.x += wanted->x - before.x;
        m.y += wanted->y - before.y;
        if (axis == 0) {
            float x = o.x + o.width / 2;
            t->guide[0][0] = (Vector2){ x, fminf(m.y, o.y) };
            t->guide[0][1] = (Vector2){ x, fmaxf(m.y + m.height, o.y + o.height) };
        } else {
            float y = o.y + o.height / 2;
            t->guide[1][0] = (Vector2){ fminf(m.x, o.x), y };
            t->guide[1][1] = (Vector2){ fmaxf(m.x + m.width, o.x + o.width), y };
        }
        t->guideOn[axis] = true;
    }
}

// Rejilla: el centro del símbolo que se arrastra (el que se pulsó) cae en un punto de la
// rejilla; los demás seleccionados se mueven lo mismo. El grupo no sale de la hoja
static void SnapGroupToGrid(SelectionTool *t, const Document *doc, Vector2 *wanted, Rectangle g, Vector2 page)
{
    t->guideOn[0] = t->guideOn[1] = false;
    int index = DocFindById(doc, t->pressedId);
    if (index < 0) return;

    // Centro del símbolo antes de empezar a mover (ahora está desplazado 'applied')
    Rectangle b = doc->shapes[index].bounds;
    Vector2 start  = { b.x + b.width / 2 - t->applied.x, b.y + b.height / 2 - t->applied.y };
    Vector2 target = GridSnap((Vector2){ start.x + wanted->x, start.y + wanted->y });
    wanted->x = Clampf(target.x - start.x, -g.x, page.x - (g.x + g.width));
    wanted->y = Clampf(target.y - start.y, -g.y, page.y - (g.y + g.height));
}

// Mueve el tramo que se arrastra (en paralelo). Si el imán está activo, se ajusta para pasar
// por el centro de los símbolos que une. Si el desplazamiento no es posible entero (la línea
// dejaría de tocar un símbolo), se queda en el límite
static void ApplySegmentShift(SelectionTool *t, Connection *conn, const Document *doc,
                              Vector2 world, float snap)
{
    Vector2 a = t->segPath[t->segIndex], b = t->segPath[t->segIndex + 1];
    float   len = Distance(a, b);
    if (len <= 0.0f) return;
    Vector2 nrm = { -(b.y - a.y) / len, (b.x - a.x) / len };
    float   d   = (world.x - t->pressWorld.x) * nrm.x + (world.y - t->pressWorld.y) * nrm.y;

    t->guideOn[0] = t->guideOn[1] = false;
    float d0 = d, bestDistance = snap;   // gana el ajuste más cercano a donde está el ratón
    if (snap > 0.0f) {
        int   ids[2] = { conn->fromId, conn->toId };
        for (int k = 0; k < 2; k++) {
            int index = DocFindById(doc, ids[k]);
            if (index < 0) continue;
            Vector2 c  = RectCenter(doc->shapes[index].bounds);
            float   ds = (c.x - a.x) * nrm.x + (c.y - a.y) * nrm.y;
            if (fabsf(d0 - ds) < bestDistance) {
                bestDistance = fabsf(d0 - ds);
                d = ds;
                // Guía: del centro del símbolo a lo largo del tramo
                Vector2 a2 = { a.x + nrm.x * ds, a.y + nrm.y * ds }, b2 = { b.x + nrm.x * ds, b.y + nrm.y * ds };
                Vector2 far = (Distance(c, a2) > Distance(c, b2)) ? a2 : b2;
                t->guide[0][0] = c;
                t->guide[0][1] = far;
                t->guideOn[0]  = true;
            }
        }
    }

    // También se alinea con los demás tramos paralelos de la misma línea: así una
    // "escalera" se endereza llevando un tramo a la altura del otro
    if (snap > 0.0f) {
        for (int k = 0; k + 1 < t->segCount; k++) {
            if (k == t->segIndex) continue;
            Vector2 p = t->segPath[k], q = t->segPath[k + 1];
            float   lk = Distance(p, q);
            if (lk <= 0.0f) continue;
            float cross = ((q.x - p.x) * (b.y - a.y) - (q.y - p.y) * (b.x - a.x)) / (lk * len);
            if (fabsf(cross) > 0.01f) continue;   // no es paralelo
            float ds = (p.x - a.x) * nrm.x + (p.y - a.y) * nrm.y;
            if (fabsf(d0 - ds) < bestDistance) {
                bestDistance = fabsf(d0 - ds);
                d = ds;
                Vector2 mid = { (a.x + b.x) / 2 + nrm.x * ds, (a.y + b.y) / 2 + nrm.y * ds };
                t->guide[0][0] = (Vector2){ (p.x + q.x) / 2, (p.y + q.y) / 2 };
                t->guide[0][1] = mid;
                t->guideOn[0]  = true;
            }
        }
    }

    Connection moved;
    if (DocConnectionShiftSegment(doc, &t->segBase, t->segPath, t->segCount, t->segIndex, d, &moved)) {
        *conn = moved;
        return;
    }
    // No cabe entero: el mayor desplazamiento posible en esa dirección (búsqueda binaria)
    t->guideOn[0] = false;
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 14; i++) {
        float mid = (lo + hi) / 2;
        if (DocConnectionShiftSegment(doc, &t->segBase, t->segPath, t->segCount, t->segIndex, d * mid, &moved))
            lo = mid;
        else
            hi = mid;
    }
    if (DocConnectionShiftSegment(doc, &t->segBase, t->segPath, t->segCount, t->segIndex, d * lo, &moved))
        *conn = moved;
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
    t->handle             = -1;
    t->startBounds        = (Rectangle){ 0, 0, 0, 0 };
    t->bendIndex          = -1;
    t->lastBendIndex      = -1;
    t->lastBendTime       = -1.0;
    t->endIndex           = -1;
    t->lastEndIndex       = -1;
    t->lastEndTime        = -1.0;
    t->labelGrab          = (Vector2){ 0, 0 };
    t->guideOn[0]         = t->guideOn[1] = false;
    t->segIndex           = -1;
    t->segCount           = 0;
}

bool SelectionToolIsBusy(const SelectionTool *t)
{
    return t->mode == SELECT_MOVING || t->mode == SELECT_RESIZING || t->mode == SELECT_ROTATING ||
           t->mode == SELECT_BENDING || t->mode == SELECT_ENDPOINT || t->mode == SELECT_LABEL ||
           t->mode == SELECT_SEGMENT;
}

int SelectionToolCursor(const SelectionTool *t, const Selection *sel, const Document *doc,
                        Rectangle canvas, const CanvasView *view)
{
    if (t->mode == SELECT_MOVING)   return MOUSE_CURSOR_RESIZE_ALL;
    if (t->mode == SELECT_RESIZING) return HandleCursor(t->handle);
    if (t->mode == SELECT_ROTATING) return MOUSE_CURSOR_POINTING_HAND;
    if (t->mode == SELECT_BENDING)  return MOUSE_CURSOR_RESIZE_ALL;
    if (t->mode == SELECT_ENDPOINT) return MOUSE_CURSOR_RESIZE_ALL;
    if (t->mode == SELECT_LABEL)    return MOUSE_CURSOR_RESIZE_ALL;
    if (t->mode == SELECT_SEGMENT)  return MOUSE_CURSOR_RESIZE_ALL;

    // Sobre cualquier etiqueta: se puede arrastrar
    if (CheckCollisionPointRec(GetMousePosition(), canvas) &&
        DocHitTestLabel(doc, GetScreenToWorld2D(GetMousePosition(), CanvasViewCamera(view, canvas))) >= 0)
        return MOUSE_CURSOR_RESIZE_ALL;

    // Conexión seleccionada: sobre un doblez o sobre la línea, flechas de mover
    const Connection *c = SingleConnection(sel, doc);
    if (c != NULL && CheckCollisionPointRec(GetMousePosition(), canvas)) {
        Camera2D cam   = CanvasViewCamera(view, canvas);
        Vector2  world = GetScreenToWorld2D(GetMousePosition(), cam);
        if (MidpointUnderMouse(c, doc, cam) >= 0 && EndpointUnderMouse(c, doc, cam) < 0 &&
            BendUnderMouse(c, cam) < 0)
            return MOUSE_CURSOR_POINTING_HAND;
        if (EndpointUnderMouse(c, doc, cam) >= 0 || BendUnderMouse(c, cam) >= 0 ||
            OverConnection(c, doc, world, 1.0f / view->zoom))
            return MOUSE_CURSOR_RESIZE_ALL;
        return -1;
    }

    const Shape *s = SingleSelected(sel, doc);
    if (s == NULL || !CheckCollisionPointRec(GetMousePosition(), canvas)) return -1;

    int handle = HandleUnderMouse(s, CanvasViewCamera(view, canvas), 1.0f / view->zoom);
    return (handle >= 0) ? HandleCursor(handle) : -1;
}

bool SelectionToolOverHandle(const Selection *sel, const Document *doc,
                             Rectangle canvas, const CanvasView *view)
{
    if (!CheckCollisionPointRec(GetMousePosition(), canvas)) return false;
    Camera2D cam = CanvasViewCamera(view, canvas);

    const Connection *c = SingleConnection(sel, doc);
    if (c != NULL) return EndpointUnderMouse(c, doc, cam) >= 0 || BendUnderMouse(c, cam) >= 0 ||
                          MidpointUnderMouse(c, doc, cam) >= 0;

    const Shape *s = SingleSelected(sel, doc);
    return s != NULL && HandleUnderMouse(s, cam, 1.0f / view->zoom) >= 0;
}

void SelectionToolUpdate(SelectionTool *t, Selection *sel, Document *doc,
                         Rectangle canvas, const CanvasView *view)
{
    Camera2D cam      = CanvasViewCamera(view, canvas);
    float    px       = 1.0f / view->zoom;
    Vector2  mouse    = GetMousePosition();
    Vector2  world    = GetScreenToWorld2D(mouse, cam);
    Vector2  page     = PageGetSize(doc->page);
    bool     shift    = IsKeyDown(KEY_LEFT_SHIFT)   || IsKeyDown(KEY_RIGHT_SHIFT);
    bool     ctrl     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool     additive = shift || ctrl;
    // Imán (guías, ángulos rectos...) y rejilla: activados en las preferencias y sin mantener Alt.
    // Con la rejilla activa, lo que se mueve se ajusta a ella y las guías no actúan
    bool     override = SettingsSnapOverride();
    bool     grid     = SettingsGet()->grid && !override;
    bool     magnet   = SettingsGet()->magnet && !override;
    float    snap     = magnet ? SNAP_DISTANCE * px : 0.0f;

    // ---- 1) Pulsar sobre el lienzo ----
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, canvas)) {
        t->pressScreen = mouse;
        t->pressWorld  = world;
        t->additive    = additive;

        // Primero, los puntos del símbolo o de la conexión seleccionados (tienen prioridad)
        Shape      *single = SingleSelected(sel, doc);
        Connection *conn   = SingleConnection(sel, doc);
        int         handle = (single != NULL) ? HandleUnderMouse(single, cam, px) : -1;
        int         endpt  = (conn != NULL) ? EndpointUnderMouse(conn, doc, cam) : -1;
        int         bend   = (conn != NULL && endpt < 0) ? BendUnderMouse(conn, cam) : -1;
        int         mid    = (conn != NULL && endpt < 0 && bend < 0) ? MidpointUnderMouse(conn, doc, cam) : -1;

        if (endpt >= 0) {
            // Doble clic sobre un extremo: vuelve a ser automático. Clic simple: se arrastra
            if (endpt == t->lastEndIndex && GetTime() - t->lastEndTime < DOUBLE_CLICK) {
                DocConnectionClearAnchor(conn, endpt);
                t->lastEndIndex = -1;
                t->mode = SELECT_IDLE;
            } else {
                t->lastEndIndex = endpt;
                t->lastEndTime  = GetTime();
                t->endIndex     = endpt;
                t->mode         = SELECT_ENDPOINT;
            }
        } else if (bend >= 0) {
            // Doble clic sobre un doblez: se quita. Clic simple: se empieza a arrastrar
            if (bend == t->lastBendIndex && GetTime() - t->lastBendTime < DOUBLE_CLICK) {
                ConnectionRemovePoint(conn, bend);
                t->lastBendIndex = -1;
                t->mode = SELECT_IDLE;
            } else {
                t->lastBendIndex = bend;
                t->lastBendTime  = GetTime();
                t->bendIndex     = bend;
                t->mode          = SELECT_BENDING;
            }
        } else if (mid >= 0) {
            // Punto medio de un tramo: al arrastrarlo se crea un doblez nuevo ahí
            Vector2 mids[CONN_PATH_MAX];
            bool    usable[CONN_PATH_MAX];
            SegmentMidpoints(conn, doc, cam, mids, usable);
            t->bendIndex = DocConnectionInsertIndex(doc, conn, mids[mid]);
            t->mode      = SELECT_BEND_PENDING;
        } else if (DocHitTestLabel(doc, world) >= 0) {
            // Etiqueta de una conexión: se selecciona la conexión y, si se arrastra, se mueve
            const Connection *lc = &doc->conns[DocHitTestLabel(doc, world)];
            Rectangle box = DocConnectionLabelBounds(doc, lc);
            if (additive) SelToggle(sel, lc->id);
            else          SelSetSingle(sel, lc->id);
            t->pressedId = lc->id;
            t->labelGrab = (Vector2){ box.x + box.width / 2 - world.x, box.y + box.height / 2 - world.y };
            t->mode      = SelContains(sel, lc->id) ? SELECT_LABEL_PENDING : SELECT_IDLE;
        } else if (conn != NULL && OverConnection(conn, doc, world, px)) {
            // Pulsar sobre la línea seleccionada: si se arrastra, ese tramo se mueve en paralelo
            t->mode = SELECT_SEGMENT_PENDING;
        } else if (handle == HANDLE_ROTATE) {
            t->mode = SELECT_ROTATING;
        } else if (handle >= 0) {
            t->mode        = SELECT_RESIZING;
            t->handle      = handle;
            t->startBounds = single->bounds;
        } else {
            int index     = DocHitTest(doc, world);
            int connIndex = (index < 0) ? DocHitTestConnection(doc, world, CONN_HIT * px) : -1;
            if (connIndex >= 0) {
                // Conexión: se selecciona (se mueve sola junto con sus símbolos)
                int id = doc->conns[connIndex].id;
                if (additive) SelToggle(sel, id);
                else          SelSetSingle(sel, id);
                t->pressedId = id;
                t->mode      = SELECT_IDLE;
            } else if (index >= 0) {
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
            Rectangle g = t->groupStart;
            Vector2 wanted = {
                Clampf(world.x - t->pressWorld.x, -g.x, page.x - (g.x + g.width)),
                Clampf(world.y - t->pressWorld.y, -g.y, page.y - (g.y + g.height)),
            };
            if (grid) SnapGroupToGrid(t, doc, &wanted, g, page);
            else      SnapGroupMove(t, sel, doc, &wanted, snap, g, page);
            SelMove(sel, doc, (Vector2){ wanted.x - t->applied.x, wanted.y - t->applied.y });
            t->applied = wanted;
        }

        Shape *single = SingleSelected(sel, doc);
        if (single != NULL && t->mode == SELECT_RESIZING) ApplyResize(t, single, world, page, ctrl);
        if (single != NULL && t->mode == SELECT_ROTATING) ApplyRotation(single, world, shift, page);

        // Doblar una conexión: al empezar a arrastrar la línea se inserta un punto nuevo
        Connection *conn = SingleConnection(sel, doc);
        if (conn != NULL && t->mode == SELECT_BEND_PENDING && MovedEnough(mouse, t->pressScreen)) {
            if (ConnectionInsertPoint(conn, t->bendIndex, ClampToPage(world, page)))
                t->mode = SELECT_BENDING;
            else
                t->mode = SELECT_IDLE;   // ya tiene el máximo de dobleces
        }
        if (conn != NULL && t->mode == SELECT_BENDING &&
            t->bendIndex >= 0 && t->bendIndex < conn->pointCount) {
            conn->points[t->bendIndex] = ClampToPage(grid ? GridSnap(world) : world, page);
            if (!grid) DocConnectionSnapBend(doc, conn, t->bendIndex, snap);
        }

        // Mover un tramo en paralelo: al empezar, la conexión se "materializa" (extremos fijados
        // y un doblez en cada esquina) para poder mover ese tramo sin cambiar los demás
        if (conn != NULL && t->mode == SELECT_SEGMENT_PENDING && MovedEnough(mouse, t->pressScreen)) {
            if (DocConnectionMaterialize(doc, conn, &t->segBase, t->segPath, &t->segCount)) {
                t->segIndex = NearestSegment(t->segPath, t->segCount, t->pressWorld);
                t->mode     = SELECT_SEGMENT;
            } else {
                t->mode = SELECT_IDLE;   // demasiadas esquinas
            }
        }
        if (conn != NULL && t->mode == SELECT_SEGMENT) ApplySegmentShift(t, conn, doc, world, snap);

        // Arrastrar una etiqueta: queda unida al punto más cercano de su línea
        if (t->mode == SELECT_LABEL_PENDING && MovedEnough(mouse, t->pressScreen)) t->mode = SELECT_LABEL;
        if (t->mode == SELECT_LABEL) {
            int index = DocFindConnectionById(doc, t->pressedId);
            if (index >= 0)
                DocConnectionMoveLabel(doc, &doc->conns[index],
                                       (Vector2){ world.x + t->labelGrab.x, world.y + t->labelGrab.y });
        }

        // Arrastrar un extremo: se desliza por el contorno de su símbolo (sin despegarse).
        // Solo se fija de verdad cuando el ratón se ha movido (un clic suelto no cambia nada)
        if (conn != NULL && t->mode == SELECT_ENDPOINT && MovedEnough(mouse, t->pressScreen))
            DocConnectionSetAnchor(doc, conn, t->endIndex, world, snap);
    }

    // ---- 3) Soltar ----
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && t->mode != SELECT_IDLE) {
        // Tras mover dobleces, tramos o extremos, se quitan los dobleces que sobran
        // (por ejemplo, dos que se han juntado al enderezar la línea)
        Connection *conn = SingleConnection(sel, doc);
        if (conn != NULL && (t->mode == SELECT_BENDING || t->mode == SELECT_SEGMENT ||
                             t->mode == SELECT_ENDPOINT))
            DocConnectionSimplify(doc, conn);

        if (t->mode == SELECT_PENDING && !t->additive && t->pressedWasSelected) {
            // Clic (sin arrastrar) sobre uno de varios seleccionados: queda solo ese
            SelSetSingle(sel, t->pressedId);
        } else if (t->mode == SELECT_MARQUEE && MovedEnough(mouse, t->pressScreen)) {
            // Recuadro: se seleccionan los símbolos que quedan enteros dentro
            Rectangle box = RectFromPoints(t->pressWorld, world);
            for (int i = 0; i < doc->count; i++)
                if (RectContains(box, ShapeVisualBounds(&doc->shapes[i])))
                    SelAdd(sel, doc->shapes[i].id);
        }
        t->mode       = SELECT_IDLE;
        t->handle     = -1;
        t->endIndex   = -1;
        t->segIndex   = -1;
        t->guideOn[0] = t->guideOn[1] = false;
    }
}

// Marco girado alrededor de un símbolo (en el caso normal, rotación 0, es un rectángulo)
static void DrawRotatedFrame(const Shape *s, float pad, float thick, Color color)
{
    Vector2 c  = RectCenter(s->bounds);
    float   hw = s->bounds.width / 2 + pad, hh = s->bounds.height / 2 + pad;
    Vector2 local[4] = { { -hw, -hh }, { hw, -hh }, { hw, hh }, { -hw, hh } };
    Vector2 p[4];
    for (int i = 0; i < 4; i++) {
        Vector2 r = Rotate(local[i], s->rotation);
        p[i] = (Vector2){ c.x + r.x, c.y + r.y };
    }
    for (int i = 0; i < 4; i++) DrawLineEx(p[i], p[(i + 1) % 4], thick, color);
}

void SelectionToolDraw(const SelectionTool *t, const Selection *sel, const Document *doc,
                       Rectangle canvas, const CanvasView *view)
{
    float px  = 1.0f / view->zoom;   // 1 píxel de pantalla en unidades del lienzo
    float pad = SELECT_PADDING * px;

    BeginScissorMode((int)canvas.x, (int)canvas.y, (int)canvas.width, (int)canvas.height);
    BeginMode2D(CanvasViewCamera(view, canvas));

        const Shape *single = SingleSelected(sel, doc);

        if (single != NULL) {
            // Un solo símbolo: marco (girado si hace falta) y sus puntos
            DrawRotatedFrame(single, pad, 1.5f * px, COL_ACCENT);

            if (single->type == SHAPE_SPECIALIZATION) {
                Vector2 top = HandleWorld(single, 1, px);
                Vector2 rot = HandleWorld(single, HANDLE_ROTATE, px);
                DrawLineEx(top, rot, px, COL_ACCENT);
                DrawCircleV(rot, 5.0f * px, WHITE);
                DrawCircleLinesV(rot, 5.0f * px, COL_ACCENT);
            }

            float hs = HANDLE_SIZE * px;
            for (int h = 0; h < HANDLE_COUNT; h++) {
                Vector2   p = HandleWorld(single, h, px);
                Rectangle r = { p.x - hs / 2, p.y - hs / 2, hs, hs };
                DrawRectangleRec(r, WHITE);
                DrawRectangleLinesEx(r, px, COL_ACCENT);
            }
        } else {
            // Varios: un marco alrededor de cada símbolo
            for (int i = 0; i < sel->count; i++) {
                int index = DocFindById(doc, sel->ids[i]);
                if (index < 0) continue;
                Rectangle b = ShapeVisualBounds(&doc->shapes[index]);
                DrawRectangleLinesEx((Rectangle){ b.x - pad, b.y - pad, b.width + 2 * pad, b.height + 2 * pad },
                                     1.5f * px, COL_ACCENT);
            }
        }

        // Conexiones seleccionadas: se resaltan en azul
        for (int i = 0; i < sel->count; i++) {
            int index = DocFindConnectionById(doc, sel->ids[i]);
            if (index < 0) continue;
            const Connection *c = &doc->conns[index];
            CanvasDrawConnection(doc, c, 4.0f * px, Fade(COL_ACCENT, 0.45f));
            CanvasDrawConnection(doc, c, 1.5f, COL_ACCENT);
            if (c->label[0] != '\0') {
                CanvasDrawLabel(doc, c, COL_ACCENT);
                DrawRectangleLinesEx(DocConnectionLabelBounds(doc, c), px, Fade(COL_ACCENT, 0.5f));
            }
        }

        // Conexión seleccionada sola: sus puntos de doblez y sus dos extremos
        // (extremo automático: círculo blanco; fijado a mano: círculo relleno de azul)
        const Connection *conn = SingleConnection(sel, doc);
        if (conn != NULL) {
            float hs = HANDLE_SIZE * px;
            for (int i = 0; i < conn->pointCount; i++) {
                Vector2   p = conn->points[i];
                Rectangle r = { p.x - hs / 2, p.y - hs / 2, hs, hs };
                DrawRectangleRec(r, WHITE);
                DrawRectangleLinesEx(r, px, COL_ACCENT);
            }

            // Puntos medios de los tramos (pequeños rombos): arrastrándolos se crea un doblez
            Camera2D cam = CanvasViewCamera(view, canvas);
            Vector2  mids[CONN_PATH_MAX];
            bool     usable[CONN_PATH_MAX];
            int      segments = SegmentMidpoints(conn, doc, cam, mids, usable);
            float    md = 3.5f * px;
            for (int i = 0; i < segments; i++) {
                if (!usable[i]) continue;
                Vector2 p = mids[i];
                Vector2 q[4] = { { p.x, p.y - md }, { p.x + md, p.y }, { p.x, p.y + md }, { p.x - md, p.y } };
                GfxFillPolygon(q, 4, WHITE);
                GfxStrokePolygon(q, 4, px, COL_ACCENT);
            }

            Vector2 path[CONN_PATH_MAX];
            int     n = DocConnectionPath(doc, conn, path);
            if (n >= 2) {
                Vector2 ends[2]     = { path[0], path[n - 1] };
                bool    anchored[2] = { conn->fromAnchored, conn->toAnchored };
                for (int e = 0; e < 2; e++) {
                    DrawCircleV(ends[e], END_RADIUS * px, anchored[e] ? COL_ACCENT : WHITE);
                    DrawCircleLinesV(ends[e], END_RADIUS * px, COL_ACCENT);
                }
            }
        }

        // Guías de alineación (mientras se mueve algo con el imán activo)
        if (t->mode == SELECT_MOVING || t->mode == SELECT_SEGMENT)
            for (int axis = 0; axis < 2; axis++)
                if (t->guideOn[axis])
                    GfxDashedLine(t->guide[axis][0], t->guide[axis][1], px, 5.0f * px, 3.0f * px, COL_GUIDE);

        // Recuadro de selección
        if (t->mode == SELECT_MARQUEE && MovedEnough(GetMousePosition(), t->pressScreen)) {
            Vector2   world = GetScreenToWorld2D(GetMousePosition(), CanvasViewCamera(view, canvas));
            Rectangle box   = RectFromPoints(t->pressWorld, world);
            DrawRectangleRec(box, Fade(COL_ACCENT, 0.10f));
            DrawRectangleLinesEx(box, px, COL_ACCENT);
        }

    EndMode2D();
    EndScissorMode();
}
