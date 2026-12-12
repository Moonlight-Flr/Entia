// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <string.h>
#include "shape.h"
#include "settings.h"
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

Vector2 ShapeBoundaryPoint(const Shape *s, Vector2 toward)
{
    Rectangle b  = s->bounds;
    Vector2   c  = RectCenter(b);
    float     hw = b.width / 2, hh = b.height / 2;
    float     dx = toward.x - c.x, dy = toward.y - c.y;
    if ((dx == 0.0f && dy == 0.0f) || hw <= 0.0f || hh <= 0.0f) return c;

    // Se busca t tal que c + t·(dx, dy) quede justo sobre el contorno
    float t;
    switch (s->type) {
        case SHAPE_RELATION:
        case SHAPE_IDENT_RELATION:      // rombo: |x|/hw + |y|/hh = 1
            t = 1.0f / (fabsf(dx) / hw + fabsf(dy) / hh);
            break;

        case SHAPE_ATTRIBUTE:
        case SHAPE_MULTIVALUED:
        case SHAPE_DERIVED:             // elipse: (x/hw)² + (y/hh)² = 1
            t = 1.0f / sqrtf((dx / hw) * (dx / hw) + (dy / hh) * (dy / hh));
            break;

        case SHAPE_SPECIALIZATION: {    // triángulo (puede estar girado): corte con cada lado
            Vector2 p[3];
            TrianglePoints(b, s->rotation, p);
            t = 1e9f;
            for (int i = 0; i < 3; i++) {
                Vector2 a = p[i], e = { p[(i + 1) % 3].x - a.x, p[(i + 1) % 3].y - a.y };
                float den = dx * e.y - dy * e.x;
                if (fabsf(den) < 1e-6f) continue;                       // paralelos
                float ti = ((a.x - c.x) * e.y - (a.y - c.y) * e.x) / den;  // a lo largo del rayo
                float u  = ((a.x - c.x) * dy  - (a.y - c.y) * dx)  / den;  // a lo largo del lado
                if (ti > 0.0f && u >= 0.0f && u <= 1.0f && ti < t) t = ti;
            }
            if (t == 1e9f) return c;
            break;
        }

        default: {                      // rectángulo
            float tx = (dx != 0.0f) ? hw / fabsf(dx) : 1e9f;
            float ty = (dy != 0.0f) ? hh / fabsf(dy) : 1e9f;
            t = MinF(tx, ty);
            break;
        }
    }
    return (Vector2){ c.x + dx * t, c.y + dy * t };
}

// Punto del contorno en la dirección 'angle' (radianes) desde el centro
static Vector2 BoundaryAtAngle(const Shape *s, Vector2 c, float angle)
{
    return ShapeBoundaryPoint(s, (Vector2){ c.x + cosf(angle) * 100.0f, c.y + sinf(angle) * 100.0f });
}

static float DistSq(Vector2 a, Vector2 b)
{
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

Vector2 ShapeNearestBoundaryPoint(const Shape *s, Vector2 p)
{
    // Vale para cualquier forma: se recorre el contorno en pasos de 1° y luego se afina
    // alrededor del mejor (cada punto probado está exactamente sobre el contorno)
    Vector2 c = RectCenter(s->bounds);
    const float step = 0.0174532925f;
    float   bestAngle = 0.0f, bestDist = 1e30f;

    for (int i = 0; i < 360; i++) {
        float d = DistSq(BoundaryAtAngle(s, c, i * step), p);
        if (d < bestDist) { bestDist = d; bestAngle = i * step; }
    }
    for (int i = -20; i <= 20; i++) {
        float a = bestAngle + i * step / 20.0f;
        float d = DistSq(BoundaryAtAngle(s, c, a), p);
        if (d < bestDist) { bestDist = d; bestAngle = a; }
    }
    return BoundaryAtAngle(s, c, bestAngle);
}

Vector2 ShapeWorldToLocal(const Shape *s, Vector2 world)
{
    Vector2 c  = RectCenter(s->bounds);
    float   hw = s->bounds.width / 2, hh = s->bounds.height / 2;
    if (hw <= 0.0f || hh <= 0.0f) return (Vector2){ 0, 0 };

    float dx = world.x - c.x, dy = world.y - c.y;
    float cs = cosf(s->rotation * DEG2RAD_F), sn = sinf(s->rotation * DEG2RAD_F);
    // Giro inverso (-rotation)
    return (Vector2){ (dx * cs + dy * sn) / hw, (-dx * sn + dy * cs) / hh };
}

Vector2 ShapeLocalToWorld(const Shape *s, Vector2 local)
{
    Vector2 c  = RectCenter(s->bounds);
    float   dx = local.x * s->bounds.width / 2, dy = local.y * s->bounds.height / 2;
    float   cs = cosf(s->rotation * DEG2RAD_F), sn = sinf(s->rotation * DEG2RAD_F);
    return (Vector2){ c.x + dx * cs - dy * sn, c.y + dx * sn + dy * cs };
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
            GfxFillRect(b, fill);
            GfxStrokeRect(b, lineWidth, stroke);
            if (type == SHAPE_WEAK_ENTITY) {
                Rectangle inner = { b.x + gap, b.y + gap, b.width - 2 * gap, b.height - 2 * gap };
                GfxStrokeRect(inner, lineWidth, stroke);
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

#define TEXT_PADDING   4.0f    // margen interior entre el texto y el borde

static float MaxF(float a, float b) { return (a > b) ? a : b; }

bool ShapeHasEditableText(const Shape *s)
{
    (void)s;
    return true;   // todos, también el triángulo (por defecto "ES", pero puede ser "tipo", "categoría"...)
}

// Zona interior donde cabe el texto, según la forma:
//  - rectángulo: la caja menos un margen
//  - rombo: el rectángulo más grande que cabe dentro (la mitad de ancho y de alto)
//  - elipse: el rectángulo inscrito (≈ 70 % de ancho y de alto)
//  - triángulo: una caja alrededor del baricentro
static Rectangle TextArea(ShapeType type, Rectangle b)
{
    Vector2 c   = RectCenter(b);
    float   gap = DoubleGap(b);
    float   w, h;

    switch (type) {
        case SHAPE_ENTITY:          w = b.width - 2 * TEXT_PADDING;          h = b.height - 2 * TEXT_PADDING;          break;
        case SHAPE_WEAK_ENTITY:     w = b.width - 2 * (gap + TEXT_PADDING);  h = b.height - 2 * (gap + TEXT_PADDING);  break;
        case SHAPE_RELATION:        w = b.width * 0.5f;                       h = b.height * 0.5f;                       break;
        case SHAPE_IDENT_RELATION:  w = b.width * 0.5f - gap;                 h = b.height * 0.5f - gap;                 break;
        case SHAPE_MULTIVALUED:     w = (b.width - 2 * gap) * 0.70f;          h = (b.height - 2 * gap) * 0.70f;          break;
        // Triángulo invertido: el texto se centra en el baricentro (a 1/3 de la base). Una caja de
        // 0,50·ancho × 0,30·alto centrada ahí cabe entera dentro del triángulo
        case SHAPE_SPECIALIZATION:  w = b.width * 0.50f;                      h = b.height * 0.30f;                      break;
        default:                    w = b.width * 0.70f;                      h = b.height * 0.70f;                      break;
    }
    w = MaxF(w, 1.0f);
    h = MaxF(h, 1.0f);
    return (Rectangle){ c.x - w / 2, c.y - h / 2, w, h };
}

// ¿Cabe el texto en la caja 'b' con ese tamaño de letra?
static bool FitsAt(const Shape *s, Rectangle b, float fontSize, TextLayout *out)
{
    Rectangle area = TextArea(s->type, b);
    TextLayoutBuild(out, s->text, fontSize, s->type == SHAPE_SPECIALIZATION, area.width);   // el del triángulo, en negrita
    return !out->overflow && TextLayoutHeight(out) <= area.height;
}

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

void ShapeLayoutText(const Shape *s, TextLayout *out)
{
    if (!FitsAt(s, s->bounds, s->fontSize, out)) {
        // No cabe con su letra: se busca la letra más grande que quepa (búsqueda binaria)
        float lo = SHAPE_MIN_FONT, hi = s->fontSize;
        for (int i = 0; i < 10; i++) {
            float mid = (lo + hi) / 2;
            if (FitsAt(s, s->bounds, mid, out)) lo = mid; else hi = mid;
        }
        FitsAt(s, s->bounds, lo, out);
    }

    // Colocación: bloque centrado verticalmente, cada línea centrada horizontalmente
    Vector2 anchor = TextAnchor(s);
    float   top    = anchor.y - TextLayoutHeight(out) / 2;
    for (int i = 0; i < out->count; i++) {
        out->lines[i].x = anchor.x - out->lines[i].width / 2;
        out->lines[i].y = top + i * out->lineHeight;
    }
}

bool ShapeTextFits(const Shape *s, Rectangle bounds)
{
    if (!ShapeHasEditableText(s)) return true;
    TextLayout layout;
    float size = SettingsGet()->shrinkText ? SHAPE_MIN_FONT : s->fontSize;
    return FitsAt(s, bounds, size, &layout);
}

void ShapeGrowToFitText(Shape *s, Vector2 page)
{
    TextLayout layout;
    if (!ShapeHasEditableText(s) || FitsAt(s, s->bounds, s->fontSize, &layout)) return;

    Rectangle b0 = s->bounds;
    Vector2   c  = RectCenter(b0);

    // Escala máxima: la que hace que el símbolo ocupe toda la hoja
    float maxScale = MinF(page.x / b0.width, page.y / b0.height);
    if (maxScale < 1.0f) maxScale = 1.0f;

    // Escala mínima con la que el texto cabe (búsqueda binaria)
    float lo = 1.0f, hi = maxScale;
    for (int i = 0; i < 14; i++) {
        float mid = (lo + hi) / 2;
        Rectangle b = { c.x - b0.width * mid / 2, c.y - b0.height * mid / 2,
                        b0.width * mid, b0.height * mid };
        if (FitsAt(s, b, s->fontSize, &layout)) hi = mid; else lo = mid;
    }

    float w = b0.width * hi, h = b0.height * hi;
    float x = c.x - w / 2,   y = c.y - h / 2;

    // Si al crecer se sale de la hoja, se desplaza hacia dentro
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + w > page.x) x = page.x - w;
    if (y + h > page.y) y = page.y - h;
    s->bounds = (Rectangle){ x, y, w, h };
}

void ShapeDraw(const Shape *s)
{
    ShapeDrawGeometry(s->type, s->bounds, s->rotation, SHAPE_LINE_WIDTH,
                      COL_SHAPE_FILL, COL_SHAPE_STROKE);

    if (s->text[0] == '\0') return;

    TextLayout layout;
    ShapeLayoutText(s, &layout);

    char line[SHAPE_TEXT_MAX];
    for (int i = 0; i < layout.count; i++) {
        const TextLine *l = &layout.lines[i];
        memcpy(line, s->text + l->start, (size_t)l->length);
        line[l->length] = '\0';
        GfxText(line, l->x, l->y, layout.fontSize, layout.bold, COL_SHAPE_TEXT);

        // Subrayado: clave primaria (continuo) o discriminador (discontinuo)
        float uy = l->y + layout.fontSize + 1.0f;
        Vector2 a = { l->x, uy }, b = { l->x + l->width, uy };
        if (s->underline == UNDERLINE_SOLID)
            GfxLine(a, b, 1.0f, COL_SHAPE_TEXT);
        else if (s->underline == UNDERLINE_DASHED)
            GfxDashedLine(a, b, 1.0f, 4.0f, 3.0f, COL_SHAPE_TEXT);
    }
}
