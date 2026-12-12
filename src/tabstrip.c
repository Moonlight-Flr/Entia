// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "tabstrip.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"

#define FONT            14
#define TAB_MIN_W      110.0f   // ancho de una pestaña cuando sobra sitio...
#define TAB_MAX_W      230.0f
#define TAB_SQUEEZED_W  70.0f   // ...y lo mínimo cuando hay muchas
#define TAB_GAP          2.0f
#define TEXT_PAD        14.0f   // margen izquierdo del nombre
#define CLOSE_SIZE      18.0f
#define PLUS_SIZE       24.0f
#define TOOLTIP_DELAY    0.6
#define HOVER_PLUS      DOC_TABS_MAX
#define DRAG_START       6.0f   // píxeles que hay que mover el ratón para empezar a arrastrar

// Nombre con * si hay cambios sin guardar
static void Label(const DocTab *tab, char *out, size_t size)
{
    char name[256];
    DocTabName(tab, name, sizeof name);
    snprintf(out, size, "%s%s", name, FileStateIsDirty(&tab->file, &tab->history) ? "*" : "");
}

void TabStripInit(TabStrip *s)
{
    *s = (TabStrip){ 0 };
    s->hover   = -1;
    s->pressed = -1;
}

static void Layout(TabStrip *s, Rectangle area, const DocTabs *tabs)
{
    s->count = tabs->count;

    // Ancho natural de cada una; si no caben todas, todas iguales y más estrechas
    float widths[DOC_TABS_MAX], total = 0.0f;
    for (int i = 0; i < tabs->count; i++) {
        char label[300];
        Label(tabs->items[i], label, sizeof label);
        float w = TEXT_PAD + MeasureUiText(label, FONT) + 8.0f + CLOSE_SIZE + 8.0f;
        widths[i] = (w < TAB_MIN_W) ? TAB_MIN_W : (w > TAB_MAX_W) ? TAB_MAX_W : w;
        total += widths[i] + TAB_GAP;
    }
    float room = area.width - PLUS_SIZE - 12.0f;
    if (total > room) {
        float each = room / (float)tabs->count - TAB_GAP;
        if (each < TAB_SQUEEZED_W) each = TAB_SQUEEZED_W;
        for (int i = 0; i < tabs->count; i++) widths[i] = each;
    }

    float x = area.x;
    for (int i = 0; i < tabs->count; i++) {
        s->tabs[i]  = (Rectangle){ x, area.y + 2.0f, widths[i], area.height - 2.0f };
        s->close[i] = (Rectangle){ x + widths[i] - CLOSE_SIZE - 7.0f,
                                   area.y + 2.0f + (area.height - 2.0f - CLOSE_SIZE) / 2,
                                   CLOSE_SIZE, CLOSE_SIZE };
        x += widths[i] + TAB_GAP;
    }
    s->plus = (Rectangle){ x + 4.0f, area.y + (area.height - PLUS_SIZE) / 2 + 1.0f, PLUS_SIZE, PLUS_SIZE };
}

TabStripAction TabStripUpdate(TabStrip *s, Rectangle area, const DocTabs *tabs)
{
    Layout(s, area, tabs);
    Vector2 mouse = GetMousePosition();

    int hover = -1;
    for (int i = 0; i < s->count; i++)
        if (CheckCollisionPointRec(mouse, s->tabs[i])) hover = i;
    if (CheckCollisionPointRec(mouse, s->plus)) hover = HOVER_PLUS;
    if (hover != s->hover) { s->hover = hover; s->hoverStart = GetTime(); }

    TabStripAction act = { TABSTRIP_NONE, -1, -1 };

    // Arrastrando una pestaña: sigue al ratón y, al tapar media pestaña de al lado, cambian de sitio
    if (s->pressed >= 0) {
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) || s->pressed >= s->count) {
            s->pressed  = -1;
            s->dragging = false;
        } else {
            if (!s->dragging && fabsf(mouse.x - s->pressX) >= DRAG_START) s->dragging = true;
            if (s->dragging) {
                int       i     = s->pressed;
                Rectangle first = s->tabs[0], last = s->tabs[s->count - 1];
                float     maxX  = last.x + last.width - s->tabs[i].width;
                s->dragX = mouse.x - s->grabDX;
                if (s->dragX < first.x) s->dragX = first.x;
                if (s->dragX > maxX)    s->dragX = maxX;
                // Cambian de sitio cuando su borde pasa la mitad de la de al lado
                float left = s->dragX, right = s->dragX + s->tabs[i].width;
                if (i > 0 && left < s->tabs[i - 1].x + s->tabs[i - 1].width / 2)
                    act = (TabStripAction){ TABSTRIP_MOVE, i, i - 1 };
                else if (i < s->count - 1 && right > s->tabs[i + 1].x + s->tabs[i + 1].width / 2)
                    act = (TabStripAction){ TABSTRIP_MOVE, i, i + 1 };
                if (act.kind == TABSTRIP_MOVE) s->pressed = act.to;
            }
            return act;   // mientras se arrastra, nada más
        }
    }

    if (hover == HOVER_PLUS) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !DocTabsFull(tabs)) act.kind = TABSTRIP_NEW;
    } else if (hover >= 0) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
            act = (TabStripAction){ TABSTRIP_CLOSE, hover, -1 };
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            bool onClose = CheckCollisionPointRec(mouse, s->close[hover]);
            act = (TabStripAction){ onClose ? TABSTRIP_CLOSE : TABSTRIP_ACTIVATE, hover, -1 };
            if (!onClose && tabs->count > 1) {   // quizá se empiece a arrastrar
                s->pressed  = hover;
                s->dragging = false;
                s->pressX   = mouse.x;
                s->grabDX   = mouse.x - s->tabs[hover].x;
                s->dragX    = s->tabs[hover].x;
            }
        }
    }
    return act;
}

static void DrawCross(Rectangle r, Color col)
{
    Vector2 c = { r.x + r.width / 2, r.y + r.height / 2 };
    DrawLineEx((Vector2){ c.x - 4, c.y - 4 }, (Vector2){ c.x + 4, c.y + 4 }, 1.4f, col);
    DrawLineEx((Vector2){ c.x + 4, c.y - 4 }, (Vector2){ c.x - 4, c.y + 4 }, 1.4f, col);
}

// Una pestaña en 'r' (la que se arrastra se dibuja donde está el ratón, no en su sitio)
static void DrawTab(const TabStrip *s, const DocTabs *tabs, int i, Rectangle r, Vector2 mouse)
{
    const DocTab *tab    = tabs->items[i];
    bool          active = (i == tabs->active);
    bool          hover  = (i == s->hover);
    float         shift  = r.x - s->tabs[i].x;   // (la X se mueve con ella)

    // La activa, del color del lienzo y pegada a él (parecen una sola pieza); las demás, más discretas
    if (active) {
        UiDrawPanel((Rectangle){ r.x, r.y, r.width, r.height + UI_RADIUS * 2 }, COL_CANVAS_BG, BLANK, UI_RADIUS);
    } else {
        UiDrawPanel((Rectangle){ r.x, r.y, r.width, r.height - 3.0f }, hover ? COL_HOVER : COL_PANEL,
                    BLANK, UI_RADIUS);
    }

    // Nombre (cortado con "..." si no cabe, pero siempre con su * si hay cambios), rojo si
    // hay cambios sin guardar y verde si no
    char  name[256], fitted[300];
    bool  dirty = FileStateIsDirty(&tab->file, &tab->history);
    DocTabName(tab, name, sizeof name);
    float room = r.width - TEXT_PAD - CLOSE_SIZE - 12.0f - (dirty ? MeasureUiText("*", FONT) : 0.0f);
    UiEllipsize(name, FONT, room, fitted, sizeof fitted - 2);
    if (dirty) strcat(fitted, "*");
    Color col = dirty ? COL_UNSAVED : COL_SAVED;
    if (!active) col = Fade(col, 0.8f);
    DrawUiText(fitted, r.x + TEXT_PAD, r.y + (r.height - FONT) / 2 - (active ? 0.0f : 1.5f), FONT, col);

    // X: en la activa y en la que tiene el ratón encima
    if (active || hover) {
        Rectangle c = s->close[i];
        c.x += shift;
        if (!active) c.y -= 1.5f;
        if (CheckCollisionPointRec(mouse, c) && !s->dragging) UiDrawPanel(c, COL_HOVER, BLANK, 4.0f);
        DrawCross(c, COL_TEXT_MUTED);
    }
}

void TabStripDraw(const TabStrip *s, const DocTabs *tabs)
{
    Vector2 mouse   = GetMousePosition();
    int     dragged = (s->dragging && s->pressed >= 0 && s->pressed < s->count) ? s->pressed : -1;
    for (int i = 0; i < s->count && i < tabs->count; i++)
        if (i != dragged) DrawTab(s, tabs, i, s->tabs[i], mouse);
    if (dragged >= 0 && dragged < tabs->count) {   // encima de las demás
        Rectangle r = s->tabs[dragged];
        r.x = s->dragX;
        DrawTab(s, tabs, dragged, r, mouse);
    }

    // + (pestaña nueva): gris si ya hay el máximo
    bool full = DocTabsFull(tabs);
    if (!full && s->hover == HOVER_PLUS) UiDrawPanel(s->plus, COL_HOVER, BLANK, 4.0f);
    Color     col = full ? COL_DISABLED : COL_TEXT_MUTED;
    Vector2   c   = { s->plus.x + s->plus.width / 2, s->plus.y + s->plus.height / 2 };
    DrawLineEx((Vector2){ c.x - 6, c.y }, (Vector2){ c.x + 6, c.y }, 1.6f, col);
    DrawLineEx((Vector2){ c.x, c.y - 6 }, (Vector2){ c.x, c.y + 6 }, 1.6f, col);
}

void TabStripDrawTooltip(const TabStrip *s, const DocTabs *tabs)
{
    if (s->hover < 0 || IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return;
    if (GetTime() - s->hoverStart < TOOLTIP_DELAY) return;

    if (s->hover == HOVER_PLUS) {
        char text[96];
        if (DocTabsFull(tabs))
            snprintf(text, sizeof text, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
        else
            snprintf(text, sizeof text, "Pestaña nueva (Ctrl+N)");
        UiDrawTooltip(text, s->plus.x, s->plus.y + s->plus.height + 6.0f);
        return;
    }
    if (s->hover >= tabs->count) return;
    const DocTab *tab = tabs->items[s->hover];
    Rectangle     r   = s->tabs[s->hover];
    UiDrawTooltip(tab->file.path[0] != '\0' ? tab->file.path : "Aún no se ha guardado",
                  r.x, r.y + r.height + 6.0f);
}
