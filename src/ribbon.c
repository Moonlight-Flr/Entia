#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "ribbon.h"
#include "theme.h"
#include "fonts.h"
#include "gfx.h"

#define BTN_TOP        7.0f     // margen superior de los botones dentro de la barra
#define BTN_H         58.0f     // alto de un botón (icono + nombre)
#define BTN_MIN_W     46.0f     // ancho mínimo de un botón
#define ICON_SIZE     22.0f     // lado del icono
#define SMALL_ICON    16.0f     // lado del icono de los botones pequeños
#define LABEL_FONT    12        // letra del nombre de cada botón
#define GROUP_GAP      7.0f     // espacio a cada lado de la línea entre grupos
#define SMALL_BTN     22.0f     // botones − y + del tamaño de letra
#define FONT_FIELD_W  40.0f     // ancho del campo del tamaño de letra
#define TOOLTIP_DELAY  0.5      // segundos con el ratón encima antes de mostrar la ayuda
#define TOOLTIP_FONT  13
#define REPEAT_DELAY   0.45     // segundos manteniendo − o + antes de empezar a repetir
#define REPEAT_EVERY   0.07     // segundos entre repeticiones

#define RB_PI         3.14159265f
#define COL_DISABLED  (Color){ 175, 180, 188, 255 }

// ---------- Definición de los botones ----------

typedef struct {
    int         group;      // los botones del mismo grupo van juntos, separados por una línea
    bool        toggle;     // se queda marcado cuando está activo
    bool        small;      // botón pequeño (icono y nombre en una fila; varios en columna)
    const char *label;      // nombre debajo del icono (NULL: sin nombre propio)
    const char *tooltip;    // ayuda al dejar el ratón encima
} ItemDef;

static const ItemDef ITEMS[RB_COUNT] = {
    [RB_UNDO]       = { 0, false, false, "Deshacer",  "Deshacer (Ctrl+Z)" },
    [RB_REDO]       = { 0, false, false, "Rehacer",   "Rehacer (Ctrl+Y)" },
    [RB_PASTE]      = { 1, false, false, "Pegar",     "Pegar (Ctrl+V)" },
    [RB_CUT]        = { 1, false, true,  "Cortar",    "Cortar (Ctrl+X)" },
    [RB_COPY]       = { 1, false, true,  "Copiar",    "Copiar (Ctrl+C)" },
    [RB_DUPLICATE]  = { 1, false, true,  "Duplicar",  "Duplicar (Ctrl+D)" },
    [RB_SELECT]     = { 2, true,  false, "Cursor",    "Seleccionar y mover (C)" },
    [RB_HAND]       = { 2, true,  false, "Mano",      "Mover el lienzo (H)" },
    [RB_DELETE]     = { 3, false, false, "Borrar",    "Borrar lo seleccionado (Supr)" },
    [RB_FONT_MINUS] = { 4, false, false, NULL,        "Letra más pequeña" },
    [RB_FONT_FIELD] = { 4, false, false, NULL,        "Tamaño de letra de lo seleccionado (sin selección: de todos)" },
    [RB_FONT_PLUS]  = { 4, false, false, NULL,        "Letra más grande" },
    [RB_FONT_ALL]   = { 4, false, false, "A todos",   "Poner este tamaño de letra en todos los símbolos" },
    [RB_UL_SOLID]   = { 5, true,  false, "Clave",     "Subrayado continuo: clave primaria (atributos)" },
    [RB_UL_DASHED]  = { 5, true,  false, "Discrim.",  "Subrayado discontinuo: discriminador de entidad débil (atributos)" },
    [RB_DOUBLE]     = { 6, true,  false, "Doble",     "Línea doble: participación total" },
    [RB_ARROW]      = { 6, true,  false, "Flecha",    "Flecha: cardinalidad «a uno»" },
    [RB_ORTHO]      = { 6, true,  false, "Ortogonal", "Solo tramos horizontales y verticales (O)" },
};

// ¿Está disponible el botón? ¿Está marcado?
static void ItemStatus(RibbonItem id, const RibbonState *st, bool *enabled, bool *active)
{
    const SelInfo *in = &st->info;
    bool fontTarget = in->shapes > 0 || (!st->hasSelection && st->docShapes > 0);
    *active = false;

    switch (id) {
        case RB_UNDO:       *enabled = st->canUndo; break;
        case RB_REDO:       *enabled = st->canRedo; break;
        case RB_PASTE:      *enabled = st->canPaste; break;
        case RB_CUT:
        case RB_COPY:
        case RB_DUPLICATE:  *enabled = in->shapes > 0; break;
        case RB_SELECT:     *enabled = true; *active = (st->tool == TOOL_SELECT); break;
        case RB_HAND:       *enabled = true; *active = (st->tool == TOOL_HAND);   break;
        case RB_DELETE:     *enabled = st->hasSelection; break;
        case RB_FONT_MINUS:
        case RB_FONT_FIELD:
        case RB_FONT_PLUS:  *enabled = fontTarget; break;
        case RB_FONT_ALL:   *enabled = fontTarget && in->fontSize > 0.0f; break;
        case RB_UL_SOLID:   *enabled = in->attributes > 0; *active = (in->underline == UNDERLINE_SOLID);  break;
        case RB_UL_DASHED:  *enabled = in->attributes > 0; *active = (in->underline == UNDERLINE_DASHED); break;
        case RB_DOUBLE:     *enabled = in->conns > 0; *active = (in->doubleLine == TRI_ON); break;
        case RB_ARROW:      *enabled = in->conns > 0; *active = (in->arrow == TRI_ON);      break;
        case RB_ORTHO:      *enabled = in->conns > 0; *active = (in->orthogonal == TRI_ON); break;
        default:            *enabled = false; break;
    }
}

// ---------- Colocación ----------

static void ComputeLayout(Ribbon *r, Rectangle area)
{
    r->area = area;
    r->separatorCount = 0;

    float x = area.x + 8.0f, y = area.y + BTN_TOP;
    int   group = 0;

    for (int id = 0; id < RB_COUNT; id++) {
        const ItemDef *d = &ITEMS[id];
        if (d->group != group) {   // línea entre grupos
            x += GROUP_GAP;
            if (r->separatorCount < 8) r->separators[r->separatorCount++] = x;
            x += GROUP_GAP;
            group = d->group;
        }

        if (id == RB_FONT_MINUS || id == RB_FONT_FIELD || id == RB_FONT_PLUS) {
            // Fila pequeña: [−] [ 14 ] [+]   (con el nombre "Letra" debajo, ver RibbonDraw)
            float w = (id == RB_FONT_FIELD) ? FONT_FIELD_W : SMALL_BTN;
            r->rects[id] = (Rectangle){ x, y + 6.0f, w, 24.0f };
            x += w + ((id == RB_FONT_PLUS) ? 8.0f : 3.0f);
            continue;
        }

        if (d->small) {
            // Columna de botones pequeños: se colocan uno debajo de otro
            int first = id, rows = 0;
            float w = 0.0f;
            while (id < RB_COUNT && ITEMS[id].small && ITEMS[id].group == d->group) {
                w = fmaxf(w, SMALL_ICON + 6.0f + MeasureUiText(ITEMS[id].label, LABEL_FONT) + 10.0f);
                id++;
                rows++;
            }
            float rowH = BTN_H / (float)rows;
            for (int k = 0; k < rows; k++)
                r->rects[first + k] = (Rectangle){ x, y + k * rowH, w, rowH - 1.0f };
            x += w + 2.0f;
            id--;   // el bucle de fuera avanza
            continue;
        }

        float w = fmaxf(BTN_MIN_W, MeasureUiText(d->label, LABEL_FONT) + 12.0f);
        r->rects[id] = (Rectangle){ x, y, w, BTN_H };
        x += w + 2.0f;
    }
}

static RibbonItem ItemAt(const Ribbon *r, Vector2 p)
{
    for (int id = 0; id < RB_COUNT; id++)
        if (CheckCollisionPointRec(p, r->rects[id])) return (RibbonItem)id;
    return RB_NONE;
}

// ---------- Funciones públicas ----------

void RibbonInit(Ribbon *r)
{
    *r = (Ribbon){ 0 };
    r->fontInput.maxLength  = 2;
    r->fontInput.digitsOnly = true;
    r->hover = RB_NONE;
    r->held  = RB_NONE;
}

RibbonAction RibbonUpdate(Ribbon *r, Rectangle area, const RibbonState *state)
{
    RibbonAction action = { RB_NONE, 0.0f };
    ComputeLayout(r, area);

    Vector2    mouse = GetMousePosition();
    RibbonItem over  = CheckCollisionPointRec(mouse, area) ? ItemAt(r, mouse) : RB_NONE;

    // Ayuda: se cuenta el tiempo que el ratón lleva sobre el mismo botón
    if (over != r->hover) { r->hover = over; r->hoverStart = GetTime(); }

    // Escribiendo el tamaño de letra: Enter lo aplica, Esc o un clic fuera lo cancela
    if (r->fontInput.active) {
        TextInputResult res = TextInputUpdate(&r->fontInput);
        if (res == TEXTINPUT_CONFIRMED && r->fontInput.length > 0) {
            action.item  = RB_FONT_FIELD;
            action.value = (float)atoi(r->fontInput.buffer);
            return action;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && over != RB_FONT_FIELD)
            TextInputCancel(&r->fontInput);
    }

    // Mantener pulsado − o +: se repite mientras el ratón siga encima del botón
    if (r->held != RB_NONE) {
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            r->held = RB_NONE;
        } else if (over == r->held && GetTime() >= r->nextRepeat) {
            bool enabled, active;
            ItemStatus(r->held, state, &enabled, &active);
            r->nextRepeat = GetTime() + REPEAT_EVERY;
            if (enabled) action.item = r->held;
            return action;
        }
    }

    if (over == RB_NONE || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return action;

    bool enabled, active;
    ItemStatus(over, state, &enabled, &active);
    if (!enabled) return action;

    r->hoverStart = 1e9;   // al pulsar, la ayuda se oculta
    if (over == RB_FONT_FIELD) {
        if (!r->fontInput.active) {
            char current[8] = "";
            if (state->info.fontSize > 0.0f) snprintf(current, sizeof current, "%d", (int)state->info.fontSize);
            TextInputBegin(&r->fontInput, current);
        }
        return action;
    }
    if (over == RB_FONT_MINUS || over == RB_FONT_PLUS) {
        r->held       = over;
        r->nextRepeat = GetTime() + REPEAT_DELAY;
    }
    action.item = over;
    return action;
}

// ---------- Iconos (dibujados con líneas, en una caja de ICON_SIZE × ICON_SIZE) ----------

static void ArrowCurve(Rectangle b, bool redo, Color col)
{
    // Media circunferencia por arriba y punta de flecha en el extremo de salida
    Vector2 c = { b.x + b.width / 2, b.y + b.height / 2 + 3.0f };
    float   radius = 7.0f;
    Vector2 prev = { 0 };
    for (int i = 0; i <= 12; i++) {
        float   a = RB_PI + RB_PI * (float)i / 12.0f;   // de 180° a 360° (la mitad de arriba)
        Vector2 p = { c.x + cosf(a) * radius, c.y + sinf(a) * radius };
        if (i > 0) DrawLineEx(prev, p, 1.8f, col);
        prev = p;
    }
    float   side = redo ? 1.0f : -1.0f;
    Vector2 end  = { c.x + side * radius, c.y };
    DrawLineEx(end, (Vector2){ end.x - 3.5f, end.y - 3.5f }, 1.8f, col);
    DrawLineEx(end, (Vector2){ end.x + 3.5f, end.y - 3.5f }, 1.8f, col);
}

static void PointerIcon(Rectangle b, Color col)
{
    float x = b.x + 6.0f, y = b.y + 2.0f;
    Vector2 p[7] = {
        { x, y }, { x, y + 16 }, { x + 4, y + 12 }, { x + 7, y + 18 },
        { x + 9.5f, y + 17 }, { x + 6.5f, y + 11 }, { x + 11.5f, y + 11 },
    };
    GfxStrokePolygon(p, 7, 1.5f, col);
}

static void HandIcon(Rectangle b, Color col)
{
    float x = b.x + 4.0f, y = b.y + 2.0f;
    const float fingerX[4] = { 3.0f, 6.5f, 10.0f, 13.5f };
    const float fingerTop[4] = { 3.0f, 0.5f, 1.0f, 3.5f };
    for (int i = 0; i < 4; i++)
        DrawLineEx((Vector2){ x + fingerX[i], y + 10 }, (Vector2){ x + fingerX[i], y + fingerTop[i] }, 2.6f, col);
    DrawRectangleRounded((Rectangle){ x + 1.5f, y + 8, 13.5f, 10 }, 0.45f, 6, col);
    DrawLineEx((Vector2){ x + 2.5f, y + 13 }, (Vector2){ x - 1.5f, y + 8.5f }, 2.6f, col);
}

static void TrashIcon(Rectangle b, Color col)
{
    float x = b.x + 4.0f, y = b.y + 2.0f;
    DrawLineEx((Vector2){ x, y + 4 }, (Vector2){ x + 14, y + 4 }, 1.6f, col);                  // tapa
    DrawRectangleLinesEx((Rectangle){ x + 4.5f, y + 0.5f, 5, 3.5f }, 1.2f, col);             // asa
    Vector2 body[4] = { { x + 1.5f, y + 6 }, { x + 12.5f, y + 6 }, { x + 11.5f, y + 19 }, { x + 2.5f, y + 19 } };
    GfxStrokePolygon(body, 4, 1.5f, col);
    for (int i = 0; i < 3; i++)
        DrawLineEx((Vector2){ x + 4.5f + i * 2.5f, y + 9 }, (Vector2){ x + 4.5f + i * 2.5f, y + 16 }, 1.0f, col);
}

static void PageWithLetterIcon(Rectangle b, Color col)
{
    DrawRectangleLinesEx((Rectangle){ b.x + 3, b.y + 1, 16, 20 }, 1.3f, col);
    float w = MeasureUiText("Aa", 12);
    DrawUiText("Aa", b.x + 11 - w / 2, b.y + 5, 12, col);
}

static void UnderlineIcon(Rectangle b, bool dashed, Color col)
{
    float w = MeasureUiText("abc", 14);
    float x = b.x + (b.width - w) / 2;
    DrawUiText("abc", x, b.y + 1, 14, col);
    Vector2 a = { x, b.y + 18 }, e = { x + w, b.y + 18 };
    if (dashed) GfxDashedLine(a, e, 1.4f, 3.0f, 2.0f, col);
    else        DrawLineEx(a, e, 1.4f, col);
}

static void PasteIcon(Rectangle b, Color col)
{
    // Tablilla con pinza y una hoja delante
    DrawRectangleLinesEx((Rectangle){ b.x + 3, b.y + 3, 13, 17 }, 1.4f, col);
    DrawRectangleRec((Rectangle){ b.x + 6.5f, b.y + 1, 6, 4 }, col);
    DrawRectangleRec((Rectangle){ b.x + 10, b.y + 9, 10, 12 }, COL_PANEL);
    DrawRectangleLinesEx((Rectangle){ b.x + 10, b.y + 9, 10, 12 }, 1.3f, col);
}

// Iconos pequeños (caja de SMALL_ICON)
static void ScissorsIcon(Rectangle b, Color col)
{
    Vector2 c1 = { b.x + 4, b.y + 12.5f }, c2 = { b.x + 12, b.y + 12.5f };
    DrawCircleLinesV(c1, 2.6f, col);
    DrawCircleLinesV(c2, 2.6f, col);
    DrawLineEx((Vector2){ c1.x + 1.5f, c1.y - 2 }, (Vector2){ b.x + 12, b.y + 1.5f }, 1.3f, col);
    DrawLineEx((Vector2){ c2.x - 1.5f, c2.y - 2 }, (Vector2){ b.x + 4, b.y + 1.5f }, 1.3f, col);
}

static void CopyIcon(Rectangle b, bool plus, Color col)
{
    DrawRectangleLinesEx((Rectangle){ b.x + 1, b.y + 1, 9, 10 }, 1.2f, col);
    DrawRectangleRec((Rectangle){ b.x + 5, b.y + 5, 9, 10 }, COL_PANEL);
    DrawRectangleLinesEx((Rectangle){ b.x + 5, b.y + 5, 9, 10 }, 1.2f, col);
    if (plus) {
        DrawLineEx((Vector2){ b.x + 9.5f, b.y + 7.5f }, (Vector2){ b.x + 9.5f, b.y + 12.5f }, 1.3f, col);
        DrawLineEx((Vector2){ b.x + 7, b.y + 10 }, (Vector2){ b.x + 12, b.y + 10 }, 1.3f, col);
    }
}

static void OrthoIcon(Rectangle b, Color col)
{
    Vector2 p[4] = { { b.x + 1, b.y + 17 }, { b.x + 10, b.y + 17 }, { b.x + 10, b.y + 5 }, { b.x + 21, b.y + 5 } };
    for (int i = 0; i < 3; i++) DrawLineEx(p[i], p[i + 1], 1.5f, col);
}

static void DrawIcon(RibbonItem id, Rectangle box, Color col)
{
    switch (id) {
        case RB_UNDO:      ArrowCurve(box, false, col); break;
        case RB_REDO:      ArrowCurve(box, true, col);  break;
        case RB_PASTE:     PasteIcon(box, col);         break;
        case RB_CUT:       ScissorsIcon(box, col);      break;
        case RB_COPY:      CopyIcon(box, false, col);   break;
        case RB_DUPLICATE: CopyIcon(box, true, col);    break;
        case RB_SELECT:    PointerIcon(box, col);       break;
        case RB_HAND:      HandIcon(box, col);          break;
        case RB_DELETE:    TrashIcon(box, col);         break;
        case RB_FONT_ALL:  PageWithLetterIcon(box, col); break;
        case RB_UL_SOLID:  UnderlineIcon(box, false, col); break;
        case RB_UL_DASHED: UnderlineIcon(box, true, col);  break;
        case RB_DOUBLE:    ConnKindDrawIcon(CONN_KIND_DOUBLE, box, col); break;
        case RB_ARROW:     ConnKindDrawIcon(CONN_KIND_ARROW, box, col);  break;
        case RB_ORTHO:     OrthoIcon(box, col); break;
        default: break;
    }
}

// ---------- Dibujo ----------

static void DrawCentered(const char *text, Rectangle r, int size, Color col)
{
    float w = MeasureUiText(text, size);
    DrawUiText(text, r.x + (r.width - w) / 2, r.y + (r.height - size) / 2, size, col);
}

// Fondo del botón: marcado (activo), resaltado (ratón encima) o nada
static void DrawButtonBack(Rectangle rect, bool enabled, bool active, bool hovered)
{
    if (active) {
        DrawRectangleRounded(rect, 0.15f, 6, Fade(COL_ACCENT, 0.14f));
        DrawRectangleRoundedLinesEx(rect, 0.15f, 6, 1.0f, Fade(COL_ACCENT, 0.55f));
    } else if (enabled && hovered) {
        DrawRectangleRounded(rect, 0.15f, 6, COL_HOVER);
    }
}

static void DrawFontField(const Ribbon *r, const RibbonState *st, bool enabled)
{
    Rectangle f = r->rects[RB_FONT_FIELD];
    const TextInput *in = &r->fontInput;
    int fs = 14;

    if (in->active) {
        DrawRectangleRounded(f, 0.2f, 6, COL_PAGE);
        DrawRectangleRoundedLinesEx(f, 0.2f, 6, 1.0f, COL_ACCENT);
        float tw = MeasureUiText(in->buffer, fs);
        float tx = f.x + (f.width - tw) / 2, ty = f.y + (f.height - fs) / 2;
        if (in->selectAll && in->length > 0) {
            DrawRectangleRec((Rectangle){ tx - 2, ty - 1, tw + 4, fs + 2.0f }, COL_ACCENT);
            DrawUiText(in->buffer, tx, ty, fs, COL_PAGE);
        } else {
            DrawUiText(in->buffer, tx, ty, fs, COL_TEXT);
            if (((int)(GetTime() * 2.0)) % 2 == 0)
                DrawRectangleRec((Rectangle){ tx + tw + 1, ty, 1, (float)fs }, COL_TEXT);
        }
        return;
    }

    DrawRectangleRounded(f, 0.2f, 6, enabled ? COL_PAGE : COL_PANEL);
    DrawRectangleRoundedLinesEx(f, 0.2f, 6, 1.0f, COL_PANEL_BORDER);
    if (enabled && st->info.fontSize > 0.0f) {   // tamaños distintos: el campo se queda vacío
        char text[8];
        snprintf(text, sizeof text, "%d", (int)st->info.fontSize);
        DrawCentered(text, f, fs, COL_TEXT);
    }
}

void RibbonDraw(const Ribbon *r, const RibbonState *state)
{
    Rectangle a = r->area;
    BeginScissorMode((int)a.x, (int)a.y, (int)a.width, (int)a.height);

    for (int i = 0; i < r->separatorCount; i++)
        DrawLineEx((Vector2){ r->separators[i], a.y + 10 }, (Vector2){ r->separators[i], a.y + a.height - 10 },
                   1.0f, COL_PANEL_BORDER);

    Vector2 mouse = GetMousePosition();
    for (int id = 0; id < RB_COUNT; id++) {
        bool enabled, active;
        ItemStatus((RibbonItem)id, state, &enabled, &active);
        Rectangle rect    = r->rects[id];
        bool      hovered = CheckCollisionPointRec(mouse, rect);
        Color     col     = enabled ? COL_TEXT : COL_DISABLED;

        if (id == RB_FONT_FIELD) { DrawFontField(r, state, enabled); continue; }

        DrawButtonBack(rect, enabled, active, hovered);
        if (id == RB_FONT_MINUS || id == RB_FONT_PLUS) {
            DrawCentered((id == RB_FONT_MINUS) ? "−" : "+", rect, 18, col);
            continue;
        }

        if (ITEMS[id].small) {   // icono a la izquierda y nombre al lado
            Rectangle icon = { rect.x + 4, rect.y + (rect.height - SMALL_ICON) / 2, SMALL_ICON, SMALL_ICON };
            DrawIcon((RibbonItem)id, icon, col);
            DrawUiText(ITEMS[id].label, icon.x + SMALL_ICON + 5, rect.y + (rect.height - LABEL_FONT) / 2,
                       LABEL_FONT, col);
            continue;
        }

        Rectangle icon = { rect.x + (rect.width - ICON_SIZE) / 2, rect.y + 6, ICON_SIZE, ICON_SIZE };
        DrawIcon((RibbonItem)id, icon, active ? COL_ACCENT : col);
        DrawCentered(ITEMS[id].label, (Rectangle){ rect.x, rect.y + 36, rect.width, 16 }, LABEL_FONT,
                     active ? COL_ACCENT : col);
    }

    // Nombre común de la fila del tamaño de letra
    bool fontEnabled, unused;
    ItemStatus(RB_FONT_FIELD, state, &fontEnabled, &unused);
    Rectangle m = r->rects[RB_FONT_MINUS], p = r->rects[RB_FONT_PLUS];
    DrawCentered("Letra", (Rectangle){ m.x, a.y + BTN_TOP + 36, p.x + p.width - m.x, 16 }, LABEL_FONT,
                 fontEnabled ? COL_TEXT : COL_DISABLED);

    EndScissorMode();
}

void RibbonDrawTooltip(const Ribbon *r)
{
    if (r->hover == RB_NONE || IsMouseButtonDown(MOUSE_BUTTON_LEFT) || r->fontInput.active) return;
    if (GetTime() - r->hoverStart < TOOLTIP_DELAY) return;

    const char *text = ITEMS[r->hover].tooltip;
    Rectangle   b    = r->rects[r->hover];
    float w = MeasureUiText(text, TOOLTIP_FONT) + 16.0f, h = TOOLTIP_FONT + 12.0f;
    float x = b.x, y = r->area.y + r->area.height + 4.0f;
    if (x + w > GetScreenWidth() - 4) x = GetScreenWidth() - 4 - w;

    Rectangle box = { x, y, w, h };
    DrawRectangleRounded(box, 0.3f, 6, (Color){ 50, 52, 58, 240 });
    DrawUiText(text, x + 8, y + 6, TOOLTIP_FONT, (Color){ 245, 245, 248, 255 });
}
