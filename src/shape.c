#include <math.h>
#include <string.h>
#include "shape.h"
#include "gfx.h"
#include "fonts.h"
#include "theme.h"

#define SHAPE_LINE_WIDTH   1.5f    // grosor del contorno en el lienzo
#define SHAPE_FONT_SIZE    14.0f   // tamaño de letra por defecto
#define DEG2RAD_F          0.0174532925f

// ---------- Datos de cada tipo ----------

typedef struct {
    const char *name;
    const char *defaultText;
    Vector2     size;
} ShapeInfo;

static const ShapeInfo SHAPE_INFO[SHAPE_TYPE_COUNT] = {
    [SHAPE_ENTITY]         = { "Entidad",                 "Entidad",    { 140, 60 } },
    [SHAPE_WEAK_ENTITY]    = { "Entidad débil",           "Entidad",    { 140, 60 } },
    [SHAPE_RELATION]       = { "Relación",                "Relación",   { 130, 70 } },
    [SHAPE_IDENT_RELATION] = { "Relación identificadora", "Relación",   { 130, 70 } },
    [SHAPE_ATTRIBUTE]      = { "Atributo",                "atributo",   { 120, 46 } },
    [SHAPE_MULTIVALUED]    = { "Atributo multivalorado",  "atributo",   { 120, 46 } },
    [SHAPE_DERIVED]        = { "Atributo derivado",       "atributo",   { 120, 46 } },
    [SHAPE_SPECIALIZATION] = { "Especialización (ES)",    "ES",         {  60, 50 } },
};

const char *ShapeTypeName(ShapeType type)    { return SHAPE_INFO[type].name; }
Vector2     ShapeDefaultSize(ShapeType type) { return SHAPE_INFO[type].size; }

void ShapeInit(Shape *s, int id, ShapeType type, Vector2 center)
{
    memset(s, 0, sizeof *s);
    Vector2 size = SHAPE_INFO[type].size;

    s->id        = id;
    s->type      = type;
    s->bounds    = (Rectangle){ center.x - size.x / 2, center.y - size.y / 2, size.x, size.y };
    s->rotation  = 0.0f;
    s->fontSize  = (type == SHAPE_SPECIALIZATION) ? 11.0f : SHAPE_FONT_SIZE;
    s->underline = UNDERLINE_NONE;
    strncpy(s->text, SHAPE_INFO[type].defaultText, SHAPE_TEXT_MAX - 1);
}

// ---------- Geometría ----------

static float MinF(float a, float b) { return (a < b) ? a : b; }

static Vector2 RectCenter(Rectangle r)
{
    return (Vector2){ r.x + r.width / 2, r.y + r.height / 2 };
}

// Separación entre las dos líneas de las formas dobles
static float DoubleGap(Rectangle b)
{
    return MinF(5.0f, MinF(b.width, b.height) * 0.12f);
}

// Rombo inscrito en la caja; 'inset' lo encoge manteniendo la separación perpendicular
static void DiamondPoints(Rectangle b, float inset, Vector2 out[4])
{
    Vector2 c  = RectCenter(b);
    float   hw = b.width / 2, hh = b.height / 2;
    float   edge = sqrtf(hw * hw + hh * hh);
    hw -= inset * edge / hh;
    hh -= inset * edge / (b.width / 2);

    out[0] = (Vector2){ c.x, c.y - hh };   // arriba
    out[1] = (Vector2){ c.x + hw, c.y };   // derecha
    out[2] = (Vector2){ c.x, c.y + hh };   // abajo
    out[3] = (Vector2){ c.x - hw, c.y };   // izquierda
}

// Triángulo ES: sin rotar, la base está arriba y el vértice abajo (invertido)
static void TrianglePoints(Rectangle b, float rotation, Vector2 out[3])
{
    Vector2 c = RectCenter(b);
    Vector2 p[3] = {
        { b.x,               b.y },
        { b.x + b.width,     b.y },
        { c.x,               b.y + b.height },
    };

    float cs = cosf(rotation * DEG2RAD_F), sn = sinf(rotation * DEG2RAD_F);
    for (int i = 0; i < 3; i++) {
        float dx = p[i].x - c.x, dy = p[i].y - c.y;
        out[i] = (Vector2){ c.x + dx * cs - dy * sn, c.y + dx * sn + dy * cs };
    }
}

Rectangle ShapeVisualBounds(const Shape *s)
{
    if (s->type != SHAPE_SPECIALIZATION || s->rotation == 0.0f) return s->bounds;

    Vector2 t[3];
    TrianglePoints(s->bounds, s->rotation, t);
    float x0 = t[0].x, y0 = t[0].y, x1 = t[0].x, y1 = t[0].y;
    for (int i = 1; i < 3; i++) {
        if (t[i].x < x0) x0 = t[i].x;
        if (t[i].y < y0) y0 = t[i].y;
        if (t[i].x > x1) x1 = t[i].x;
        if (t[i].y > y1) y1 = t[i].y;
    }
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

bool ShapeHitTest(const Shape *s, Vector2 p)
{
    Rectangle b  = s->bounds;
    Vector2   c  = RectCenter(b);
    float     hw = b.width / 2, hh = b.height / 2;
    if (hw <= 0.0f || hh <= 0.0f) return false;

    float dx = (p.x - c.x) / hw;   // posición relativa: -1..1 dentro de la caja
    float dy = (p.y - c.y) / hh;

    switch (s->type) {
        case SHAPE_RELATION:
        case SHAPE_IDENT_RELATION:
            return fabsf(dx) + fabsf(dy) <= 1.0f;            // rombo

        case SHAPE_ATTRIBUTE:
        case SHAPE_MULTIVALUED:
        case SHAPE_DERIVED:
            return dx * dx + dy * dy <= 1.0f;                // elipse

        case SHAPE_SPECIALIZATION: {
            Vector2 t[3];
            TrianglePoints(b, s->rotation, t);
            return CheckCollisionPointTriangle(p, t[0], t[1], t[2]);
        }

        default:
            return CheckCollisionPointRec(p, b);             // rectángulos
    }
}

void ShapeDrawGeometry(ShapeType type, Rectangle b, float rotation,
                       float lineWidth, Color fill, Color stroke)
{
    Vector2 c   = RectCenter(b);
    float   gap = DoubleGap(b);

    switch (type) {
        case SHAPE_ENTITY:
        case SHAPE_WEAK_ENTITY:
            DrawRectangleRec(b, fill);
            DrawRectangleLinesEx(b, lineWidth, stroke);
            if (type == SHAPE_WEAK_ENTITY) {
                Rectangle inner = { b.x + gap, b.y + gap, b.width - 2 * gap, b.height - 2 * gap };
                DrawRectangleLinesEx(inner, lineWidth, stroke);
            }
            break;

        case SHAPE_RELATION:
        case SHAPE_IDENT_RELATION: {
            Vector2 d[4];
            DiamondPoints(b, 0.0f, d);
            GfxFillPolygon(d, 4, fill);
            GfxStrokePolygon(d, 4, lineWidth, stroke);
            if (type == SHAPE_IDENT_RELATION) {
                DiamondPoints(b, gap, d);
                GfxStrokePolygon(d, 4, lineWidth, stroke);
            }
            break;
        }

        case SHAPE_ATTRIBUTE:
        case SHAPE_MULTIVALUED:
        case SHAPE_DERIVED: {
            float rx = b.width / 2, ry = b.height / 2;
            GfxFillEllipse(c, rx, ry, fill);
            GfxStrokeEllipse(c, rx, ry, lineWidth, type == SHAPE_DERIVED, stroke);
            if (type == SHAPE_MULTIVALUED)
                GfxStrokeEllipse(c, rx - gap, ry - gap, lineWidth, false, stroke);
            break;
        }

        case SHAPE_SPECIALIZATION: {
            Vector2 t[3];
            TrianglePoints(b, rotation, t);
            GfxFillPolygon(t, 3, fill);
            GfxStrokePolygon(t, 3, lineWidth, stroke);
            break;
        }

        default:
            break;
    }
}

// ---------- Texto ----------

// Punto donde se centra el texto: el centro, salvo en el triángulo (su baricentro)
static Vector2 TextAnchor(const Shape *s)
{
    if (s->type == SHAPE_SPECIALIZATION) {
        Vector2 t[3];
        TrianglePoints(s->bounds, s->rotation, t);
        return (Vector2){ (t[0].x + t[1].x + t[2].x) / 3, (t[0].y + t[1].y + t[2].y) / 3 };
    }
    return RectCenter(s->bounds);
}

void ShapeDraw(const Shape *s)
{
    ShapeDrawGeometry(s->type, s->bounds, s->rotation, SHAPE_LINE_WIDTH,
                      COL_SHAPE_FILL, COL_SHAPE_STROKE);

    if (s->text[0] == '\0') return;

    bool    bold = (s->type == SHAPE_SPECIALIZATION);
    float   w    = MeasureDocText(s->text, s->fontSize, bold);
    Vector2 a    = TextAnchor(s);
    float   x    = a.x - w / 2;
    float   y    = a.y - s->fontSize / 2;
    DrawDocText(s->text, x, y, s->fontSize, bold, COL_SHAPE_TEXT);

    // Subrayado: clave primaria (continuo) o discriminador (discontinuo)
    float uy = y + s->fontSize + 1.0f;
    if (s->underline == UNDERLINE_SOLID)
        DrawLineEx((Vector2){ x, uy }, (Vector2){ x + w, uy }, 1.0f, COL_SHAPE_TEXT);
    else if (s->underline == UNDERLINE_DASHED)
        GfxDashedLine((Vector2){ x, uy }, (Vector2){ x + w, uy }, 1.0f, 4.0f, 3.0f, COL_SHAPE_TEXT);
}
