// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <string.h>
#include "palette.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"
#include "scroll.h"
#include "uiscale.h"

#define CONTENT_TOP        46.0f   // donde empieza la lista (debajo del título "Símbolos")
#define SECTION_TITLE_H    24.0f
#define SECTION_GAP        10.0f
#define ROW_H              42.0f
#define ROW_MARGIN          6.0f
#define ICON_W             56.0f
#define ICON_H             26.0f
#define SCROLL_STEP        40.0f
#define TOOLTIP_DELAY       0.6

typedef struct {
    bool      isShape;
    ShapeType shape;
    ConnKind  conn;
} PaletteItem;

// Orden en que aparecen en el panel: primero las figuras, después las conexiones
static const PaletteItem ITEMS[] = {
    { true,  SHAPE_ENTITY,         0 },
    { true,  SHAPE_WEAK_ENTITY,    0 },
    { true,  SHAPE_RELATION,       0 },
    { true,  SHAPE_IDENT_RELATION, 0 },
    { true,  SHAPE_ATTRIBUTE,      0 },
    { true,  SHAPE_MULTIVALUED,    0 },
    { true,  SHAPE_DERIVED,        0 },
    { true,  SHAPE_SPECIALIZATION, 0 },
    { false, 0, CONN_KIND_LINE   },
    { false, 0, CONN_KIND_DOUBLE },
    { false, 0, CONN_KIND_ARROW  },
};
#define ITEM_COUNT  ((int)(sizeof ITEMS / sizeof ITEMS[0]))

// Qué representa cada uno (ayuda al dejar el ratón encima), en el mismo orden
static const char *TIPS[] = {
    "Entidad: un tipo de objeto del que se guardan datos (Alumno, Curso...)",
    "Entidad débil: no se identifica por sí sola, depende de otra (Pago de un Préstamo)",
    "Relación: asocia entidades (Alumno «se matricula en» Curso)",
    "Relación identificadora: une una entidad débil con la entidad que la identifica",
    "Atributo: un dato de una entidad o relación (nombre, fecha...). Subrayado: clave",
    "Atributo multivalorado: puede tener varios valores (los teléfonos de una persona)",
    "Atributo derivado: se calcula a partir de otros (la edad, desde la fecha de nacimiento)",
    "Especialización: divide una entidad en subtipos (Persona: Alumno, Profesor)",
    "Línea: une dos símbolos (participación parcial)",
    "Línea doble: participación total (todos los elementos de esa entidad participan)",
    "Flecha: cardinalidad «a uno» (apunta al lado «uno» de la relación)",
};

_Static_assert(sizeof TIPS / sizeof TIPS[0] == ITEM_COUNT, "falta la ayuda de algún símbolo");

static int    hoverItem  = -1;   // fila bajo el ratón (para la ayuda)
static double hoverStart = 0.0;
#define SHAPE_COUNT 8   // las primeras filas son figuras

static float scrollOffset = 0.0f;

bool      PaletteItemIsShape(int index)   { return ITEMS[index].isShape; }
ShapeType PaletteItemType(int index)      { return ITEMS[index].shape; }
ConnKind  PaletteItemConn(int index)      { return ITEMS[index].conn; }

// ---------- Distribución ----------

static Rectangle ContentArea(Rectangle panel)
{
    return (Rectangle){ panel.x, panel.y + CONTENT_TOP, panel.width, panel.height - CONTENT_TOP - 6 };
}

static float ConnSectionTop(void)   // posición del título "Conexiones" (sin desplazamiento)
{
    return SECTION_TITLE_H + SHAPE_COUNT * ROW_H + SECTION_GAP;
}

static float ContentHeight(void)
{
    return ConnSectionTop() + SECTION_TITLE_H + (ITEM_COUNT - SHAPE_COUNT) * ROW_H;
}

static float MaxScroll(Rectangle panel)
{
    float extra = ContentHeight() - ContentArea(panel).height;
    return (extra > 0.0f) ? extra : 0.0f;
}

// Rectángulo de la fila 'index' dentro del panel (ya con el desplazamiento aplicado)
static Rectangle PaletteItemRect(Rectangle panel, int index)
{
    float top = panel.y + CONTENT_TOP - scrollOffset;
    float y   = (index < SHAPE_COUNT)
              ? top + SECTION_TITLE_H + index * ROW_H
              : top + ConnSectionTop() + SECTION_TITLE_H + (index - SHAPE_COUNT) * ROW_H;
    return (Rectangle){ panel.x + ROW_MARGIN, y, panel.width - 2 * ROW_MARGIN, ROW_H - 2 };
}

int PaletteHitTest(Rectangle panel, Vector2 point)
{
    if (!CheckCollisionPointRec(point, ContentArea(panel))) return -1;   // filas ocultas no cuentan
    for (int i = 0; i < ITEM_COUNT; i++)
        if (CheckCollisionPointRec(point, PaletteItemRect(panel, i))) return i;
    return -1;
}

void PaletteUpdate(Rectangle panel)
{
    if (CheckCollisionPointRec(GetMousePosition(), panel))
        scrollOffset -= ScrollGetMove().y * SCROLL_STEP;

    float maxScroll = MaxScroll(panel);
    if (scrollOffset > maxScroll) scrollOffset = maxScroll;
    if (scrollOffset < 0.0f)      scrollOffset = 0.0f;

    int over = PaletteHitTest(panel, GetMousePosition());
    if (over != hoverItem) { hoverItem = over; hoverStart = GetTime(); }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) hoverStart = 1e9;   // al pulsar, la ayuda se oculta
}

void PaletteDrawTooltip(Rectangle panel)
{
    if (hoverItem < 0 || IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return;
    if (GetTime() - hoverStart < TOOLTIP_DELAY) return;
    Rectangle row = PaletteItemRect(panel, hoverItem);
    UiDrawTooltip(TIPS[hoverItem], panel.x + panel.width + 6.0f, row.y + (row.height - 24.0f) / 2);
}

// ---------- Dibujo ----------

// Caja del icono: el tamaño por defecto del símbolo, encogido para caber en ICON_W x ICON_H
static Rectangle IconBox(Rectangle row, Vector2 size)
{
    float sx = ICON_W / size.x, sy = ICON_H / size.y;
    float scale = (sx < sy) ? sx : sy;
    float w = size.x * scale, h = size.y * scale;
    float cx = row.x + 8 + ICON_W / 2, cy = row.y + row.height / 2;
    return (Rectangle){ cx - w / 2, cy - h / 2, w, h };
}

// Nombre del símbolo: si el panel es estrecho, se usa una letra algo menor y, si aun así no
// cabe, se corta con "..."
static void DrawFittedName(const char *name, float x, Rectangle row, Color col)
{
    float room = row.x + row.width - 6.0f - x;
    int   fs   = 14;
    while (fs > 12 && MeasureUiText(name, fs) > room) fs--;
    char fitted[64];
    UiEllipsize(name, fs, room, fitted, sizeof fitted);
    DrawUiText(fitted, x, row.y + (row.height - fs) / 2, fs, col);
}

void PaletteDraw(Rectangle panel, int activeIndex)
{
    Vector2   mouse   = GetMousePosition();
    Rectangle content = ContentArea(panel);
    float     top     = panel.y + CONTENT_TOP - scrollOffset;

    UiBeginScissor(content);

    DrawUiText("Figuras",    panel.x + 14, top + 4,                    13, COL_TEXT_MUTED);
    DrawUiText("Conexiones", panel.x + 14, top + ConnSectionTop() + 4, 13, COL_TEXT_MUTED);

    for (int i = 0; i < ITEM_COUNT; i++) {
        Rectangle row = PaletteItemRect(panel, i);

        if (i == activeIndex)
            UiDrawPanel(row, COL_HOVER, COL_ACCENT, 4.0f);
        else if (CheckCollisionPointRec(mouse, row) && CheckCollisionPointRec(mouse, content))
            UiDrawPanel(row, COL_HOVER, BLANK, 4.0f);

        const char *name;
        if (ITEMS[i].isShape) {
            ShapeType t = ITEMS[i].shape;
            ShapeDrawGeometry(t, IconBox(row, ShapeDefaultSize(t)), 0.0f, 1.2f,
                              COL_ICON_FILL, COL_ICON_STROKE);
            name = ShapeTypeName(t);
        } else {
            Rectangle icon = { row.x + 8, row.y + row.height / 2 - ICON_H / 2, ICON_W, ICON_H };
            ConnKindDrawIcon(ITEMS[i].conn, icon, COL_ICON_STROKE);
            name = ConnKindName(ITEMS[i].conn);
        }

        DrawFittedName(name, row.x + 8 + ICON_W + 12, row, COL_TEXT);
    }

    UiEndScissor();

    // Barra de desplazamiento (solo si no cabe todo)
    float maxScroll = MaxScroll(panel);
    if (maxScroll > 0.0f) {
        float ratio  = content.height / ContentHeight();
        float barH   = content.height * ratio;
        float barY   = content.y + (content.height - barH) * (scrollOffset / maxScroll);
        UiDrawPanel((Rectangle){ panel.x + panel.width - 6, barY, 3, barH }, COL_PANEL_BORDER, BLANK, 1.5f);
    }
}
