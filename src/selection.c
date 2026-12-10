#include <stdlib.h>
#include "selection.h"

#define SEL_INITIAL_CAPACITY 16

void SelInit(Selection *sel)
{
    sel->ids      = NULL;
    sel->count    = 0;
    sel->capacity = 0;
}

void SelFree(Selection *sel)
{
    free(sel->ids);
    SelInit(sel);
}

void SelClear(Selection *sel)
{
    sel->count = 0;
}

bool SelContains(const Selection *sel, int id)
{
    for (int i = 0; i < sel->count; i++)
        if (sel->ids[i] == id) return true;
    return false;
}

void SelAdd(Selection *sel, int id)
{
    if (SelContains(sel, id)) return;

    if (sel->count == sel->capacity) {
        int  newCapacity = (sel->capacity == 0) ? SEL_INITIAL_CAPACITY : sel->capacity * 2;
        int *grown = realloc(sel->ids, (size_t)newCapacity * sizeof *grown);
        if (grown == NULL) return;
        sel->ids      = grown;
        sel->capacity = newCapacity;
    }
    sel->ids[sel->count++] = id;
}

void SelRemove(Selection *sel, int id)
{
    for (int i = 0; i < sel->count; i++) {
        if (sel->ids[i] == id) {
            sel->ids[i] = sel->ids[--sel->count];   // el orden no importa
            return;
        }
    }
}

void SelToggle(Selection *sel, int id)
{
    if (SelContains(sel, id)) SelRemove(sel, id);
    else                      SelAdd(sel, id);
}

void SelSetSingle(Selection *sel, int id)
{
    SelClear(sel);
    SelAdd(sel, id);
}

void SelSelectAll(Selection *sel, const Document *doc)
{
    SelClear(sel);
    for (int i = 0; i < doc->count; i++)     SelAdd(sel, doc->shapes[i].id);
    for (int i = 0; i < doc->connCount; i++) SelAdd(sel, doc->conns[i].id);
}

void SelPrune(Selection *sel, const Document *doc)
{
    for (int i = sel->count - 1; i >= 0; i--) {
        int id = sel->ids[i];
        if (DocFindById(doc, id) < 0 && DocFindConnectionById(doc, id) < 0)
            sel->ids[i] = sel->ids[--sel->count];
    }
}

bool SelBounds(const Selection *sel, const Document *doc, Rectangle *out)
{
    bool  found = false;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index < 0) continue;

        Rectangle b = ShapeVisualBounds(&doc->shapes[index]);
        if (!found) {
            x0 = b.x; y0 = b.y; x1 = b.x + b.width; y1 = b.y + b.height;
            found = true;
        } else {
            if (b.x < x0)              x0 = b.x;
            if (b.y < y0)              y0 = b.y;
            if (b.x + b.width  > x1)   x1 = b.x + b.width;
            if (b.y + b.height > y1)   y1 = b.y + b.height;
        }
    }

    if (found) *out = (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
    return found;
}

void SelMove(const Selection *sel, Document *doc, Vector2 delta)
{
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index < 0) continue;
        doc->shapes[index].bounds.x += delta.x;
        doc->shapes[index].bounds.y += delta.y;
    }

    for (int i = 0; i < doc->connCount; i++) {
        Connection *c = &doc->conns[i];
        if (!SelContains(sel, c->fromId) || !SelContains(sel, c->toId)) continue;
        for (int k = 0; k < c->pointCount; k++) {
            c->points[k].x += delta.x;
            c->points[k].y += delta.y;
        }
    }
}

bool SelToggleOrthogonal(const Selection *sel, Document *doc)
{
    // Si alguna no es ortogonal, todas pasan a serlo; si todas lo son, dejan de serlo
    bool any = false, allOrthogonal = true;
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindConnectionById(doc, sel->ids[i]);
        if (index < 0) continue;
        any = true;
        if (!doc->conns[index].orthogonal) allOrthogonal = false;
    }
    if (!any) return false;

    for (int i = 0; i < sel->count; i++) {
        int index = DocFindConnectionById(doc, sel->ids[i]);
        if (index >= 0) doc->conns[index].orthogonal = !allOrthogonal;
    }
    return true;
}

void SelDelete(Selection *sel, Document *doc)
{
    for (int i = 0; i < sel->count; i++) {
        int id = sel->ids[i];
        DocRemoveShapeAt(doc, DocFindById(doc, id));                  // si es un símbolo
        DocRemoveConnectionAt(doc, DocFindConnectionById(doc, id));   // si es una conexión
    }
    SelClear(sel);
}

// ---------- Propiedades de lo seleccionado ----------

#define FONT_MIN  6.0f
#define FONT_MAX 72.0f

bool ShapeTypeIsAttribute(ShapeType type)
{
    return type == SHAPE_ATTRIBUTE || type == SHAPE_MULTIVALUED || type == SHAPE_DERIVED;
}

static void Accumulate(TriState *state, bool value)
{
    TriState v = value ? TRI_ON : TRI_OFF;
    if (*state == TRI_NONE) *state = v;
    else if (*state != v)   *state = TRI_MIXED;
}

// Acumula un valor que debería ser común a varios elementos (queda en 0 si difieren)
typedef struct { float value; bool set; bool mixed; } Common;

static void CommonAdd(Common *c, float v)
{
    if (!c->set) { c->value = v; c->set = true; }
    else if (c->value != v) c->mixed = true;
}

static float CommonResult(const Common *c) { return (c->set && !c->mixed) ? c->value : 0.0f; }

void SelGetInfo(const Selection *sel, const Document *doc, SelInfo *out)
{
    *out = (SelInfo){ 0, 0, 0.0f, 0.0f, 0.0f, 0, -1, TRI_NONE, TRI_NONE, TRI_NONE };
    Common font = { 0 }, width = { 0 }, height = { 0 }, underline = { 0 };

    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index >= 0) {
            const Shape *s = &doc->shapes[index];
            out->shapes++;
            CommonAdd(&font, s->fontSize);
            CommonAdd(&width, s->bounds.width);
            CommonAdd(&height, s->bounds.height);
            if (ShapeTypeIsAttribute(s->type)) {
                out->attributes++;
                CommonAdd(&underline, (float)s->underline);
            }
            continue;
        }
        index = DocFindConnectionById(doc, sel->ids[i]);
        if (index >= 0) {
            const Connection *c = &doc->conns[index];
            out->conns++;
            CommonAdd(&font, c->labelSize);
            Accumulate(&out->doubleLine, c->doubleLine);
            Accumulate(&out->arrow,      c->arrow);
            Accumulate(&out->orthogonal, c->orthogonal);
        }
    }

    // Sin selección: el tamaño común de todo el diagrama (etiquetas vacías aparte)
    if (sel->count == 0) {
        for (int i = 0; i < doc->count; i++) CommonAdd(&font, doc->shapes[i].fontSize);
        for (int i = 0; i < doc->connCount; i++)
            if (doc->conns[i].label[0] != '\0') CommonAdd(&font, doc->conns[i].labelSize);
    }
    out->fontSize  = CommonResult(&font);
    out->width     = CommonResult(&width);
    out->height    = CommonResult(&height);
    out->underline = (underline.set && !underline.mixed) ? (int)underline.value : -1;
}

static float ClampFont(float size)
{
    if (size < FONT_MIN) return FONT_MIN;
    if (size > FONT_MAX) return FONT_MAX;
    return size;
}

static void ApplyFont(Document *doc, Shape *s, float size, float delta)
{
    s->fontSize = ClampFont((delta != 0.0f) ? s->fontSize + delta : size);
    ShapeGrowToFitText(s, PageGetSize(doc->page));
}

static void ApplyLabelFont(Connection *c, float size, float delta)
{
    c->labelSize = ClampFont((delta != 0.0f) ? c->labelSize + delta : size);
}

void SelSetFontSize(const Selection *sel, Document *doc, float size, float delta)
{
    if (sel->count == 0) {
        for (int i = 0; i < doc->count; i++)     ApplyFont(doc, &doc->shapes[i], size, delta);
        for (int i = 0; i < doc->connCount; i++) ApplyLabelFont(&doc->conns[i], size, delta);
        return;
    }
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index >= 0) { ApplyFont(doc, &doc->shapes[index], size, delta); continue; }
        index = DocFindConnectionById(doc, sel->ids[i]);
        if (index >= 0) ApplyLabelFont(&doc->conns[index], size, delta);
    }
}

void DocSetAllFontSize(Document *doc, float size)
{
    for (int i = 0; i < doc->count; i++)     ApplyFont(doc, &doc->shapes[i], size, 0.0f);
    for (int i = 0; i < doc->connCount; i++) ApplyLabelFont(&doc->conns[i], size, 0.0f);
}

// ---------- Tamaño de los símbolos ----------

#define SIZE_MIN 20.0f   // lado mínimo de un símbolo (unidades del lienzo), como al redimensionar

static bool BoundsInPage(const Shape *s, Vector2 page)
{
    Rectangle v = ShapeVisualBounds(s);
    return v.x >= 0.0f && v.y >= 0.0f && v.x + v.width <= page.x && v.y + v.height <= page.y;
}

// Si el símbolo se sale un poco de la hoja, se desplaza hacia dentro (si cabe)
static void ShiftIntoPage(Shape *s, Vector2 page)
{
    Rectangle v = ShapeVisualBounds(s);
    float dx = 0.0f, dy = 0.0f;
    if (v.x < 0.0f) dx = -v.x;
    if (v.y < 0.0f) dy = -v.y;
    if (v.x + v.width  > page.x) dx = page.x - (v.x + v.width);
    if (v.y + v.height > page.y) dy = page.y - (v.y + v.height);
    s->bounds.x += dx;
    s->bounds.y += dy;
}

// Caja con ese tamaño y el mismo centro
static Rectangle Resized(Rectangle b, float w, float h)
{
    float cx = b.x + b.width / 2, cy = b.y + b.height / 2;
    return (Rectangle){ cx - w / 2, cy - h / 2, w, h };
}

static void ApplySize(Shape *s, float w, float h, Vector2 page)
{
    Rectangle start = s->bounds;
    float w0 = start.width, h0 = start.height;
    if (w <= 0.0f) w = w0;
    if (h <= 0.0f) h = h0;
    if (w < SIZE_MIN) w = SIZE_MIN;
    if (h < SIZE_MIN) h = SIZE_MIN;

    s->bounds = Resized(start, w, h);
    ShiftIntoPage(s, page);
    if (BoundsInPage(s, page) && ShapeTextFitsAtMin(s, s->bounds)) return;

    // No es posible del todo: el tamaño válido más cercano (búsqueda binaria entre el de
    // antes y el pedido)
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 14; i++) {
        float mid = (lo + hi) / 2;
        s->bounds = Resized(start, w0 + (w - w0) * mid, h0 + (h - h0) * mid);
        ShiftIntoPage(s, page);
        if (BoundsInPage(s, page) && ShapeTextFitsAtMin(s, s->bounds)) lo = mid; else hi = mid;
    }
    s->bounds = Resized(start, w0 + (w - w0) * lo, h0 + (h - h0) * lo);
    ShiftIntoPage(s, page);
}

void SelSetSize(const Selection *sel, Document *doc, float width, float height)
{
    Vector2 page = PageGetSize(doc->page);
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index >= 0) ApplySize(&doc->shapes[index], width, height, page);
    }
}

void SelEqualizeSize(const Selection *sel, Document *doc)
{
    // Referencia: el primer símbolo que se seleccionó
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index < 0) continue;
        Rectangle ref = doc->shapes[index].bounds;
        SelSetSize(sel, doc, ref.width, ref.height);
        return;
    }
}

void SelToggleUnderline(const Selection *sel, Document *doc, Underline kind)
{
    bool any = false, all = true;
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index < 0 || !ShapeTypeIsAttribute(doc->shapes[index].type)) continue;
        any = true;
        if (doc->shapes[index].underline != kind) all = false;
    }
    if (!any) return;

    for (int i = 0; i < sel->count; i++) {
        int index = DocFindById(doc, sel->ids[i]);
        if (index >= 0 && ShapeTypeIsAttribute(doc->shapes[index].type))
            doc->shapes[index].underline = all ? UNDERLINE_NONE : kind;
    }
}

// Propiedades sí/no de una conexión que se activan desde la barra
typedef enum { CONN_FLAG_DOUBLE, CONN_FLAG_ARROW } ConnFlag;

static bool *ConnFlagOf(Connection *c, ConnFlag flag)
{
    return (flag == CONN_FLAG_DOUBLE) ? &c->doubleLine : &c->arrow;
}

// Si alguna conexión seleccionada no tiene la propiedad, todas pasan a tenerla;
// si todas la tienen, se quita (igual que el modo ortogonal)
static void ToggleConnFlag(const Selection *sel, Document *doc, ConnFlag flag)
{
    bool any = false, all = true;
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindConnectionById(doc, sel->ids[i]);
        if (index < 0) continue;
        any = true;
        if (!*ConnFlagOf(&doc->conns[index], flag)) all = false;
    }
    if (!any) return;
    for (int i = 0; i < sel->count; i++) {
        int index = DocFindConnectionById(doc, sel->ids[i]);
        if (index >= 0) *ConnFlagOf(&doc->conns[index], flag) = !all;
    }
}

void SelToggleDoubleLine(const Selection *sel, Document *doc) { ToggleConnFlag(sel, doc, CONN_FLAG_DOUBLE); }
void SelToggleArrow(const Selection *sel, Document *doc)      { ToggleConnFlag(sel, doc, CONN_FLAG_ARROW); }
