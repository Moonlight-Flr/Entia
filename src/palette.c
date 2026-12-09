#include "palette.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"

#define PALETTE_TOP        52.0f   // distancia desde arriba del panel a la primera sección
#define SECTION_TITLE_H    24.0f
#define ROW_H              46.0f
#define ROW_MARGIN          6.0f
#define ICON_W             56.0f
#define ICON_H             30.0f

// Orden en que aparecen los símbolos en el panel
static const ShapeType ITEMS[] = {
    SHAPE_ENTITY, SHAPE_WEAK_ENTITY,
    SHAPE_RELATION, SHAPE_IDENT_RELATION,
    SHAPE_ATTRIBUTE, SHAPE_MULTIVALUED, SHAPE_DERIVED,
    SHAPE_SPECIALIZATION,
};
#define ITEM_COUNT ((int)(sizeof ITEMS / sizeof ITEMS[0]))

int       PaletteItemCount(void)      { return ITEM_COUNT; }
ShapeType PaletteItemType(int index)  { return ITEMS[index]; }

Rectangle PaletteItemRect(Rectangle panel, int index)
{
    float y = panel.y + PALETTE_TOP + SECTION_TITLE_H + index * ROW_H;
    return (Rectangle){ panel.x + ROW_MARGIN, y, panel.width - 2 * ROW_MARGIN, ROW_H - 2 };
}

int PaletteHitTest(Rectangle panel, Vector2 point)
{
    for (int i = 0; i < ITEM_COUNT; i++)
        if (CheckCollisionPointRec(point, PaletteItemRect(panel, i))) return i;
    return -1;
}

// Caja del icono: el tamaño por defecto del símbolo, encogido para caber en ICON_W x ICON_H
static Rectangle IconBounds(ShapeType type, Rectangle row)
{
    Vector2 size  = ShapeDefaultSize(type);
    float   sx    = ICON_W / size.x, sy = ICON_H / size.y;
    float   scale = (sx < sy) ? sx : sy;
    float   w = size.x * scale, h = size.y * scale;
    float   cx = row.x + 8 + ICON_W / 2, cy = row.y + row.height / 2;
    return (Rectangle){ cx - w / 2, cy - h / 2, w, h };
}

void PaletteDraw(Rectangle panel, int activeIndex)
{
    Vector2 mouse = GetMousePosition();

    DrawUiText("Figuras", panel.x + 14, panel.y + PALETTE_TOP + 4, 13, COL_TEXT_MUTED);

    for (int i = 0; i < ITEM_COUNT; i++) {
        Rectangle row = PaletteItemRect(panel, i);

        if (i == activeIndex)
            UiDrawPanel(row, COL_HOVER, COL_ACCENT, 4.0f);
        else if (CheckCollisionPointRec(mouse, row))
            UiDrawPanel(row, COL_HOVER, BLANK, 4.0f);

        ShapeDrawGeometry(ITEMS[i], IconBounds(ITEMS[i], row), 0.0f, 1.2f,
                          COL_SHAPE_FILL, COL_SHAPE_STROKE);

        DrawUiText(ShapeTypeName(ITEMS[i]), row.x + 8 + ICON_W + 12,
                   row.y + (row.height - 14) / 2, 14, COL_TEXT);
    }
}
