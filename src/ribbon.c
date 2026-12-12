// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ribbon.h"
#include "ui.h"
#include "theme.h"
#include "fonts.h"
#include "gfx.h"
#include "page.h"
#include "uiscale.h"
#include "scroll.h"

#define BTN_TOP        7.0f     // margen superior de los botones dentro de la barra
#define BTN_H         58.0f     // alto de un botón grande (icono + nombre)
#define BTN_MIN_W     46.0f     // ancho mínimo de un botón grande
#define ICON_SIZE     22.0f     // lado del icono de un botón grande
#define SMALL_ICON    16.0f     // lado del icono de un botón pequeño
#define LABEL_FONT    12        // letra de los nombres
#define FIELD_FONT    13        // letra de los campos
#define GROUP_GAP      7.0f     // espacio a cada lado de la línea entre grupos
#define SMALL_BTN     22.0f     // botones − y + del tamaño de letra
#define SCROLL_ARROW_W 20.0f    // flechas para desplazar la barra cuando no cabe
#define SCROLL_STEP    48.0f    // desplazamiento por cada paso de la rueda
#define SCROLL_CLICK  180.0f    // desplazamiento por cada clic en una flecha
#define FONT_FIELD_W  40.0f     // ancho del campo del tamaño de letra
#define SIZE_FIELD_W  50.0f     // ancho de los campos de ancho y alto
#define TOOLTIP_DELAY  0.5      // segundos con el ratón encima antes de mostrar la ayuda
#define REPEAT_DELAY   0.45     // segundos manteniendo − o + antes de empezar a repetir
#define REPEAT_EVERY   0.07     // segundos entre repeticiones
#define RB_PI         3.14159265f


// ---------- Definición de los botones ----------

typedef enum {
    KIND_BIG,      // icono grande y nombre debajo
    KIND_SMALL,    // icono pequeño y nombre al lado (en columnas de varios)
    KIND_STEP,     // − / + (solo un signo)
    KIND_FIELD,    // campo numérico
    KIND_ICON,     // solo un icono pequeño (su nombre, en la ayuda)
    KIND_CHOICE    // desplegable: la opción elegida y una flecha
} ItemKind;

typedef struct {
    ItemKind    kind;
    bool        toggle;     // se queda marcado cuando está activo
    const char *label;
    const char *tooltip;    // ayuda al dejar el ratón encima
} ItemDef;

static const ItemDef ITEMS[RB_COUNT] = {
    [RB_UNDO]         = { KIND_BIG,   false, "Deshacer",  "Deshacer (Ctrl+Z)" },
    [RB_REDO]         = { KIND_BIG,   false, "Rehacer",   "Rehacer (Ctrl+Y)" },
    [RB_PASTE]        = { KIND_BIG,   false, "Pegar",     "Pegar (Ctrl+V)" },
    [RB_CUT]          = { KIND_SMALL, false, "Cortar",    "Cortar (Ctrl+X)" },
    [RB_COPY]         = { KIND_SMALL, false, "Copiar",    "Copiar (Ctrl+C)" },
    [RB_DUPLICATE]    = { KIND_SMALL, false, "Duplicar",  "Duplicar (Ctrl+D)" },
    [RB_SELECT]       = { KIND_BIG,   true,  "Cursor",    "Seleccionar y mover (C)" },
    [RB_HAND]         = { KIND_BIG,   true,  "Mano",      "Mover el lienzo (H)" },
    [RB_DELETE]       = { KIND_BIG,   false, "Borrar",    "Borrar lo seleccionado (Supr)" },
    [RB_FONT_MINUS]   = { KIND_STEP,  false, "−",         "Letra más pequeña (mantener pulsado repite)" },
    [RB_FONT_FIELD]   = { KIND_FIELD, false, NULL,        "Tamaño de letra de lo seleccionado, también de las etiquetas (sin selección: de todo)" },
    [RB_FONT_PLUS]    = { KIND_STEP,  false, "+",         "Letra más grande (mantener pulsado repite)" },
    [RB_FONT_ALL]     = { KIND_SMALL, false, "A todos",   "Poner este tamaño de letra en todos los símbolos y etiquetas" },
    [RB_WIDTH_FIELD]  = { KIND_FIELD, false, "An.",       "Ancho de los símbolos seleccionados (mm)" },
    [RB_HEIGHT_FIELD] = { KIND_FIELD, false, "Al.",       "Alto de los símbolos seleccionados (mm)" },
    [RB_SAME_SIZE]    = { KIND_SMALL, false, "Igualar",   "Igualar el tamaño al del primer símbolo seleccionado" },
    [RB_UL_SOLID]     = { KIND_SMALL, true,  "Clave",     "Subrayado continuo: clave primaria (atributos)" },
    [RB_UL_DASHED]    = { KIND_SMALL, true,  "Discrim.",  "Subrayado discontinuo: discriminador de entidad débil (atributos)" },
    [RB_DOUBLE]       = { KIND_SMALL,  true,  "Doble",     "Línea doble: participación total" },
    [RB_ARROW]        = { KIND_SMALL,  true,  "Flecha",    "Flecha: cardinalidad «a uno»" },
    [RB_ORTHO]        = { KIND_SMALL,  true,  "Ortogonal", "Solo tramos horizontales y verticales (O)" },
    [RB_GRID]         = { KIND_SMALL, true,  "Rejilla",   "Rejilla de 5 mm: los centros se ajustan a ella (G; Alt al arrastrar la anula)" },
    [RB_MAGNET]       = { KIND_SMALL, true,  "Imán",      "Guías de alineación y ángulos rectos (I; Alt al arrastrar lo anula)" },
    [RB_SHRINK]       = { KIND_SMALL, true,  "Reducir letra", "Al encoger un símbolo, reducir la letra (si no, el símbolo no encoge más que su texto)" },
    [RB_NEW]          = { KIND_BIG,   false, "Nuevo",     "Diagrama nuevo, en una pestaña nueva (Ctrl+N)" },
    [RB_OPEN]         = { KIND_BIG,   false, "Abrir",     "Abrir un diagrama .entia en una pestaña nueva (Ctrl+O)" },
    [RB_UI_MINUS]     = { KIND_STEP,  false, "−", "Interfaz más pequeña" },
    [RB_UI_PLUS]      = { KIND_STEP,  false, "+", "Interfaz más grande (hasta lo que quepa en la pantalla)" },
    [RB_UI_AUTO]      = { KIND_SMALL, true,  "Auto", "Automático: el tamaño que use Windows (Configuración > Pantalla > Escala)" },
    [RB_CONN_RESET]   = { KIND_SMALL, false, "Restablecer", "Restablecer las conexiones seleccionadas: sin dobleces y con extremos y etiqueta automáticos (R)" },
    [RB_RECENT]       = { KIND_BIG,   false, "Recientes", "Diagramas abiertos o guardados hace poco" },
    [RB_SAVE]         = { KIND_BIG,   false, "Guardar",   "Guardar (Ctrl+S)" },
    [RB_SAVE_AS]      = { KIND_BIG,   false, "Guardar como", "Guardar con otro nombre o en otra carpeta (Ctrl+Mayús+S)" },
    [RB_EXPORT_PDF]   = { KIND_BIG,   false, "PDF",       "Exportar a PDF vectorial: se ve nítido a cualquier tamaño (Ctrl+E)" },
    [RB_PNG_HD]       = { KIND_SMALL, false, "PNG HD",      "Exportar imagen PNG de 1280 píxeles de ancho" },
    [RB_PNG_FULLHD]   = { KIND_SMALL, false, "PNG Full HD", "Exportar imagen PNG de 1920 píxeles de ancho" },
    [RB_PNG_2K]       = { KIND_SMALL, false, "PNG 2K",      "Exportar imagen PNG de 2560 píxeles de ancho" },
    [RB_ALIGN_LEFT]   = { KIND_ICON, false, "", "Alinear a la izquierda (2 o más símbolos seleccionados)" },
    [RB_ALIGN_CENTER] = { KIND_ICON, false, "", "Centrar en horizontal (2 o más símbolos seleccionados)" },
    [RB_ALIGN_RIGHT]  = { KIND_ICON, false, "", "Alinear a la derecha (2 o más símbolos seleccionados)" },
    [RB_ALIGN_TOP]    = { KIND_ICON, false, "", "Alinear arriba (2 o más símbolos seleccionados)" },
    [RB_ALIGN_MIDDLE] = { KIND_ICON, false, "", "Centrar en vertical (2 o más símbolos seleccionados)" },
    [RB_ALIGN_BOTTOM] = { KIND_ICON, false, "", "Alinear abajo (2 o más símbolos seleccionados)" },
    [RB_DISTRIBUTE_H] = { KIND_ICON, false, "", "Repartir en horizontal: la misma separación entre cada uno (3 o más símbolos)" },
    [RB_DISTRIBUTE_V] = { KIND_ICON, false, "", "Repartir en vertical: la misma separación entre cada uno (3 o más símbolos)" },
    [RB_COPY_IMAGE]   = { KIND_SMALL, false, "Copiar imagen", "Copiar el diagrama como imagen, para pegarlo en Word, apuntes... (Ctrl+Mayús+C)" },
    [RB_CROP_EXPORT]  = { KIND_SMALL, true,  "Solo el diagrama", "Exportar solo la zona con dibujo, sin la hoja en blanco alrededor (PDF y PNG; con PNG, la medida es la del lado más largo)" },
    [RB_PAGE_A5]      = { KIND_BIG,   true,  "A5",      "Hoja A5 horizontal (210 × 148 mm)" },
    [RB_PAGE_A4]      = { KIND_BIG,   true,  "A4",      "Hoja A4 horizontal (297 × 210 mm)" },
    [RB_PAGE_A3]      = { KIND_BIG,   true,  "A3",      "Hoja A3 horizontal (420 × 297 mm)" },
    [RB_ARROW_OPEN]   = { KIND_BIG,   true,  "Abierta", "Punta de flecha abierta (dos trazos), en todo el diagrama" },
    [RB_ARROW_CLOSED] = { KIND_BIG,   true,  "Cerrada", "Punta de flecha cerrada (triángulo relleno), en todo el diagrama" },
    [RB_THEME_LIGHT]  = { KIND_BIG,   true,  "Claro",   "Interfaz clara" },
    [RB_THEME_DARK]   = { KIND_BIG,   true,  "Oscuro",  "Interfaz oscura (la hoja sigue siendo blanca, como al exportar)" },
    [RB_SHORTCUTS]    = { KIND_BIG,   true,  "Atajos",    "Mostrar u ocultar el panel de atajos de teclado y ratón (F1)" },
    [RB_ABOUT]        = { KIND_BIG,   false, "Acerca de", "Versión, autor, créditos y licencias" },
    // (los de las extensiones toman su nombre y su ayuda de la extensión)
    [RB_EXT_0] = { KIND_BIG, true, "", "" }, [RB_EXT_1] = { KIND_BIG, true, "", "" },
    [RB_EXT_2] = { KIND_BIG, true, "", "" }, [RB_EXT_3] = { KIND_BIG, true, "", "" },
    [RB_EXT_4] = { KIND_BIG, true, "", "" }, [RB_EXT_5] = { KIND_BIG, true, "", "" },
    [RB_EXT_6] = { KIND_BIG, true, "", "" }, [RB_EXT_7] = { KIND_BIG, true, "", "" },
    [RB_EXTNUM_MINUS_0] = { KIND_STEP, false, "−", "" }, [RB_EXTNUM_PLUS_0] = { KIND_STEP, false, "+", "" },
    [RB_EXTNUM_MINUS_1] = { KIND_STEP, false, "−", "" }, [RB_EXTNUM_PLUS_1] = { KIND_STEP, false, "+", "" },
    [RB_EXTNUM_MINUS_2] = { KIND_STEP, false, "−", "" }, [RB_EXTNUM_PLUS_2] = { KIND_STEP, false, "+", "" },
    [RB_EXTNUM_MINUS_3] = { KIND_STEP, false, "−", "" }, [RB_EXTNUM_PLUS_3] = { KIND_STEP, false, "+", "" },
    [RB_EXTCHOICE_0] = { KIND_CHOICE, false, "", "" }, [RB_EXTCHOICE_1] = { KIND_CHOICE, false, "", "" },
    [RB_EXTCHOICE_2] = { KIND_CHOICE, false, "", "" }, [RB_EXTCHOICE_3] = { KIND_CHOICE, false, "", "" },
};

// ¿Está disponible el botón? ¿Está marcado?
static void ItemStatus(RibbonItem id, const RibbonState *st, bool *enabled, bool *active)
{
    const SelInfo *in = &st->info;
    bool fontTarget = in->shapes > 0 || in->conns > 0 ||
                      (!st->hasSelection && (st->docShapes > 0 || st->docConns > 0));
    *active = false;

    switch (id) {
        case RB_UNDO:         *enabled = st->canUndo; break;
        case RB_REDO:         *enabled = st->canRedo; break;
        case RB_PASTE:        *enabled = st->canPaste; break;
        case RB_CUT:
        case RB_COPY:
        case RB_DUPLICATE:    *enabled = in->shapes > 0; break;
        case RB_SELECT:       *enabled = true; *active = (st->tool == TOOL_SELECT); break;
        case RB_HAND:         *enabled = true; *active = (st->tool == TOOL_HAND);   break;
        case RB_DELETE:       *enabled = st->hasSelection; break;
        case RB_ALIGN_LEFT: case RB_ALIGN_CENTER: case RB_ALIGN_RIGHT:
        case RB_ALIGN_TOP:  case RB_ALIGN_MIDDLE: case RB_ALIGN_BOTTOM:
            *enabled = st->info.shapes >= 2;
            break;
        case RB_DISTRIBUTE_H: case RB_DISTRIBUTE_V:
            *enabled = st->info.shapes >= 3;
            break;
        case RB_FONT_MINUS:
        case RB_FONT_FIELD:
        case RB_FONT_PLUS:    *enabled = fontTarget; break;
        case RB_FONT_ALL:     *enabled = fontTarget && in->fontSize > 0.0f; break;
        case RB_WIDTH_FIELD:
        case RB_HEIGHT_FIELD: *enabled = in->shapes > 0; break;
        case RB_SAME_SIZE:    *enabled = in->shapes > 1; break;
        case RB_UL_SOLID:     *enabled = in->attributes > 0; *active = (in->underline == UNDERLINE_SOLID);  break;
        case RB_UL_DASHED:    *enabled = in->attributes > 0; *active = (in->underline == UNDERLINE_DASHED); break;
        case RB_DOUBLE:       *enabled = in->conns > 0; *active = (in->doubleLine == TRI_ON); break;
        case RB_ARROW:        *enabled = in->conns > 0; *active = (in->arrow == TRI_ON);      break;
        case RB_ORTHO:        *enabled = in->conns > 0; *active = (in->orthogonal == TRI_ON); break;
        case RB_GRID:         *enabled = true; *active = st->grid;       break;
        case RB_MAGNET:       *enabled = true; *active = st->magnet;     break;
        case RB_SHRINK:       *enabled = true; *active = st->shrinkText; break;
        case RB_NEW:
        case RB_OPEN:
        case RB_SAVE:
        case RB_SAVE_AS:
        case RB_EXPORT_PDF:
        case RB_PNG_HD:
        case RB_PNG_FULLHD:
        case RB_PNG_2K:
        case RB_COPY_IMAGE:   *enabled = true; break;
        case RB_CROP_EXPORT:  *enabled = true; *active = st->cropExport; break;
        case RB_RECENT:       *enabled = st->recentCount > 0; break;
        case RB_CONN_RESET:   *enabled = in->conns > 0; break;
        case RB_PAGE_A5:      *enabled = true; *active = (st->page == PAGE_A5); break;
        case RB_PAGE_A4:      *enabled = true; *active = (st->page == PAGE_A4); break;
        case RB_PAGE_A3:      *enabled = true; *active = (st->page == PAGE_A3); break;
        case RB_ARROW_OPEN:   *enabled = true; *active = !st->closedArrow; break;
        case RB_ARROW_CLOSED: *enabled = true; *active = st->closedArrow;  break;
        case RB_THEME_LIGHT:  *enabled = true; *active = !st->dark; break;
        case RB_THEME_DARK:   *enabled = true; *active = st->dark;  break;
        case RB_UI_MINUS:     *enabled = st->uiCanDown; break;
        case RB_UI_PLUS:      *enabled = st->uiCanUp;   break;
        case RB_UI_AUTO:      *enabled = true; *active = st->uiAuto; break;
        case RB_SHORTCUTS:    *enabled = true; *active = st->helpOpen; break;
        case RB_ABOUT:        *enabled = true; break;
        case RB_EXT_0: case RB_EXT_1: case RB_EXT_2: case RB_EXT_3:
        case RB_EXT_4: case RB_EXT_5: case RB_EXT_6: case RB_EXT_7:
            *enabled = st->extToggleEnabled[id - RB_EXT_0];
            *active  = *enabled && st->extOn[id - RB_EXT_0];
            break;
        case RB_EXTNUM_MINUS_0: case RB_EXTNUM_MINUS_1: case RB_EXTNUM_MINUS_2: case RB_EXTNUM_MINUS_3:
            *enabled = st->extNumCanDown[(id - RB_EXTNUM_MINUS_0) / 2];
            break;
        case RB_EXTNUM_PLUS_0: case RB_EXTNUM_PLUS_1: case RB_EXTNUM_PLUS_2: case RB_EXTNUM_PLUS_3:
            *enabled = st->extNumCanUp[(id - RB_EXTNUM_PLUS_0) / 2];
            break;
        case RB_EXTCHOICE_0: case RB_EXTCHOICE_1: case RB_EXTCHOICE_2: case RB_EXTCHOICE_3:
            *enabled = st->extChoiceEnabled[id - RB_EXTCHOICE_0];
            break;
        default:              *enabled = false; break;
    }
}

// Texto que muestra un campo (vacío si los seleccionados tienen valores distintos)
static void FieldText(RibbonItem id, const RibbonState *st, char *out, size_t size)
{
    out[0] = '\0';
    float v = (id == RB_FONT_FIELD) ? st->info.fontSize
            : (id == RB_WIDTH_FIELD) ? st->info.width : st->info.height;
    if (v <= 0.0f) return;
    if (id == RB_FONT_FIELD) {
        snprintf(out, size, "%d", (int)lroundf(v));
    } else {
        snprintf(out, size, "%.1f", PageUnitsToMm(v));
        char *dot = strchr(out, '.');
        if (dot != NULL) *dot = ',';   // coma decimal
    }
}

// ---------- Colocación ----------

typedef struct { Ribbon *r; float x, y; } LayoutPen;

static bool IsExtension(RibbonItem id) { return id >= RB_EXT_0 && id <= RB_EXT_7; }
static bool IsExtNumber(RibbonItem id) { return id >= RB_EXTNUM_MINUS_0 && id <= RB_EXTNUM_PLUS_3; }
static bool IsExtChoice(RibbonItem id) { return id >= RB_EXTCHOICE_0 && id <= RB_EXTCHOICE_3; }

static const char *LabelOf(const Ribbon *r, RibbonItem id)
{
    return IsExtension(id) ? r->extLabels[id - RB_EXT_0] : ITEMS[id].label;
}

static const char *TooltipOf(const Ribbon *r, RibbonItem id)
{
    if (IsExtension(id)) return r->extTooltips[id - RB_EXT_0];
    if (IsExtNumber(id)) return r->extNumTooltips[(id - RB_EXTNUM_MINUS_0) / 2];
    if (IsExtChoice(id)) return r->extChoiceTooltips[id - RB_EXTCHOICE_0];
    return ITEMS[id].tooltip;
}

// Ajuste numérico de una extensión:   Nombre
//                                      [−] 50% [+]
static void ExtNumberBlock(LayoutPen *c, int i)
{
    Ribbon *r = c->r;
    float valueW = fmaxf(46.0f, MeasureUiText("100%", LABEL_FONT) + 14.0f);
    float rowW   = SMALL_BTN + 3.0f + valueW + 3.0f + SMALL_BTN;
    float w      = fmaxf(rowW, MeasureUiText(r->extNumLabels[i], LABEL_FONT) + 8.0f);
    float x      = c->x + (w - rowW) / 2, y = c->y + 26.0f;
    r->extNumLabel[i] = (Rectangle){ c->x, c->y + 4.0f, w, 16.0f };
    r->rects[RB_EXTNUM_MINUS_0 + 2 * i] = (Rectangle){ x, y, SMALL_BTN, 24.0f };
    r->extNumValue[i]                   = (Rectangle){ x + SMALL_BTN + 3.0f, y, valueW, 24.0f };
    r->rects[RB_EXTNUM_PLUS_0 + 2 * i]  = (Rectangle){ x + SMALL_BTN + 3.0f + valueW + 3.0f, y, SMALL_BTN, 24.0f };
    c->x += w + 6.0f;
}

// Desplegable de una extensión:   Nombre
//                                 [Al azar   v]
#define CHOICE_ARROW_W 20.0f

static void ExtChoiceBlock(LayoutPen *c, int i, const char *const *options, int optionCount)
{
    Ribbon *r = c->r;
    float boxW = 60.0f;
    for (int k = 0; k < optionCount; k++)
        boxW = fmaxf(boxW, MeasureUiText(options[k], LABEL_FONT) + 16.0f + CHOICE_ARROW_W);
    float w = fmaxf(boxW, MeasureUiText(r->extChoiceLabels[i], LABEL_FONT) + 8.0f);
    r->extChoiceLabel[i]           = (Rectangle){ c->x, c->y + 4.0f, w, 16.0f };
    r->rects[RB_EXTCHOICE_0 + i]   = (Rectangle){ c->x + (w - boxW) / 2, c->y + 26.0f, boxW, 24.0f };
    c->x += w + 6.0f;
}

// Nombre de una extensión, al principio de su grupo: en varias líneas si es largo (hasta 3)
#define GROUP_NAME_MAX_W 86.0f

static int WrapName(const char *name, char lines[3][64])
{
    int n = 0;
    lines[0][0] = '\0';
    const char *p = name;
    while (*p != '\0' && n < 3) {
        while (*p == ' ') p++;
        const char *end = p;
        while (*end != '\0' && *end != ' ') end++;
        if (end == p) break;
        char word[64];
        snprintf(word, sizeof word, "%.*s", (int)(end - p), p);
        char test[130];
        snprintf(test, sizeof test, "%s%s%s", lines[n], lines[n][0] ? " " : "", word);
        if (lines[n][0] != '\0' && MeasureUiText(test, LABEL_FONT) > GROUP_NAME_MAX_W) {
            if (++n >= 3) break;
            snprintf(lines[n], 64, "%s", word);
        } else {
            snprintf(lines[n], 64, "%.63s", test);
        }
        p = end;
    }
    return (n < 3 && lines[n][0] != '\0') ? n + 1 : n;
}

static void GroupName(LayoutPen *c, int g)
{
    char  lines[3][64];
    int   n = WrapName(c->r->extGroupNames[g], lines);
    float w = 0.0f;
    for (int i = 0; i < n; i++) w = fmaxf(w, MeasureUiText(lines[i], LABEL_FONT));
    c->r->extGroupName[g] = (Rectangle){ c->x, c->y, w + 4.0f, BTN_H };
    c->x += w + 4.0f + 10.0f;
}

// Tamaño de la interfaz:   Tamaño de la interfaz
//                          [−] 125% [+]  [Auto]
static void UiSizeBlock(LayoutPen *c)
{
    Ribbon     *r     = c->r;
    const char *title = "Tamaño de la interfaz";
    float valueW = fmaxf(46.0f, MeasureUiText("200%", LABEL_FONT) + 14.0f);
    float autoW  = SMALL_ICON + 6.0f + MeasureUiText(ITEMS[RB_UI_AUTO].label, LABEL_FONT) + 10.0f;
    float rowW   = SMALL_BTN + 3.0f + valueW + 3.0f + SMALL_BTN + 6.0f + autoW;
    float w      = fmaxf(rowW, MeasureUiText(title, LABEL_FONT) + 8.0f);
    float x      = c->x + (w - rowW) / 2, y = c->y + 26.0f;
    r->uiSizeLabel       = (Rectangle){ c->x, c->y + 4.0f, w, 16.0f };
    r->rects[RB_UI_MINUS] = (Rectangle){ x, y, SMALL_BTN, 24.0f };
    r->uiSizeValue       = (Rectangle){ x + SMALL_BTN + 3.0f, y, valueW, 24.0f };
    r->rects[RB_UI_PLUS]  = (Rectangle){ x + SMALL_BTN + 3.0f + valueW + 3.0f, y, SMALL_BTN, 24.0f };
    r->rects[RB_UI_AUTO]  = (Rectangle){ r->rects[RB_UI_PLUS].x + SMALL_BTN + 6.0f, y, autoW, 24.0f };
    c->x += w + 6.0f;
}

static void Separator(LayoutPen *c)
{
    c->x += GROUP_GAP;
    if (c->r->separatorCount < 16) c->r->separators[c->r->separatorCount++] = c->x;
    c->x += GROUP_GAP;
}

static void Big(LayoutPen *c, RibbonItem id)
{
    float w = fmaxf(BTN_MIN_W, MeasureUiText(LabelOf(c->r, id), LABEL_FONT) + 12.0f);
    c->r->rects[id] = (Rectangle){ c->x, c->y, w, BTN_H };
    c->x += w + 2.0f;
}

// Columna de botones pequeños, uno debajo de otro, repartidos en el alto de la barra
static void SmallColumn(LayoutPen *c, const RibbonItem *ids, int count)
{
    float w = 0.0f;
    for (int i = 0; i < count; i++)
        w = fmaxf(w, SMALL_ICON + 6.0f + MeasureUiText(ITEMS[ids[i]].label, LABEL_FONT) + 10.0f);
    float rowH = BTN_H / (float)count;
    for (int i = 0; i < count; i++)
        c->r->rects[ids[i]] = (Rectangle){ c->x, c->y + i * rowH, w, rowH - 1.0f };
    c->x += w + 2.0f;
}

// Como SmallColumn, pero con el alto de fila de una columna de 'rows' (aunque tenga menos
// botones: quedan arriba, alineados con los de la columna de al lado)
static void SmallColumnRows(LayoutPen *c, const RibbonItem *ids, int count, int rows)
{
    float w = 0.0f;
    for (int i = 0; i < count; i++)
        w = fmaxf(w, SMALL_ICON + 6.0f + MeasureUiText(ITEMS[ids[i]].label, LABEL_FONT) + 10.0f);
    float rowH = BTN_H / (float)rows;
    for (int i = 0; i < count; i++)
        c->r->rects[ids[i]] = (Rectangle){ c->x, c->y + i * rowH, w, rowH - 1.0f };
    c->x += w + 2.0f;
}

// Letra:   [−] [14] [+]
//          [Aa A todos]
static void FontBlock(LayoutPen *c)
{
    Ribbon *r = c->r;
    float x = c->x, y = c->y + 4.0f;
    r->rects[RB_FONT_MINUS] = (Rectangle){ x, y, SMALL_BTN, 24.0f };
    x += SMALL_BTN + 3.0f;
    r->rects[RB_FONT_FIELD] = (Rectangle){ x, y, FONT_FIELD_W, 24.0f };
    x += FONT_FIELD_W + 3.0f;
    r->rects[RB_FONT_PLUS]  = (Rectangle){ x, y, SMALL_BTN, 24.0f };
    x += SMALL_BTN;
    float w = x - c->x;
    r->rects[RB_FONT_ALL]   = (Rectangle){ c->x, c->y + 34.0f, w, 22.0f };
    c->x += w + 2.0f;
}

// Tamaño:  An. [37,0] mm
//          Al. [15,9] mm
//          [Igualar]
static void SizeBlock(LayoutPen *c)
{
    Ribbon *r = c->r;
    float labelW = fmaxf(MeasureUiText("An.", LABEL_FONT), MeasureUiText("Al.", LABEL_FONT)) + 6.0f;
    float unitW  = MeasureUiText("mm", LABEL_FONT) + 10.0f;
    float rowH   = BTN_H / 3.0f;
    r->rects[RB_WIDTH_FIELD]  = (Rectangle){ c->x + labelW, c->y + 1.0f,        SIZE_FIELD_W, rowH - 2.0f };
    r->rects[RB_HEIGHT_FIELD] = (Rectangle){ c->x + labelW, c->y + rowH + 1.0f, SIZE_FIELD_W, rowH - 2.0f };
    float w = labelW + SIZE_FIELD_W + unitW;
    r->rects[RB_SAME_SIZE]    = (Rectangle){ c->x, c->y + 2 * rowH, w, rowH - 1.0f };
    c->x += w + 2.0f;
}

// Alinear y repartir: botones de solo icono, en 3 filas
//   [izq] [centro] [der]
//   [arr] [medio]  [abj]
//   [rep. horiz.] [rep. vert.]
static void AlignBlock(LayoutPen *c)
{
    Ribbon    *r = c->r;
    float      rowH = BTN_H / 3.0f, cell = 24.0f;
    RibbonItem rows[3][3] = { { RB_ALIGN_LEFT, RB_ALIGN_CENTER, RB_ALIGN_RIGHT },
                              { RB_ALIGN_TOP,  RB_ALIGN_MIDDLE, RB_ALIGN_BOTTOM },
                              { RB_DISTRIBUTE_H, RB_DISTRIBUTE_V, RB_NONE } };
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++)
            if (rows[y][x] != RB_NONE)
                r->rects[rows[y][x]] = (Rectangle){ c->x + x * (cell + 1.0f), c->y + y * rowH, cell, rowH - 1.0f };
    c->x += 3 * (cell + 1.0f) + 2.0f;
}

// Coloca los botones de la pestaña (desplazados a la izquierda lo que diga scrollX).
// Devuelve dónde acaba el último
static float PlaceItems(Ribbon *r, Rectangle area, int tab)
{
    r->area = area;
    r->tab  = tab;
    r->separatorCount = 0;
    for (int id = 0; id < RB_COUNT; id++) r->rects[id] = (Rectangle){ 0, 0, 0, 0 };   // ocultos
    LayoutPen c = { r, area.x + 8.0f - r->scrollX, area.y + BTN_TOP };

    if (tab == RIBBON_TAB_FILE) {
        Big(&c, RB_NEW);
        Big(&c, RB_OPEN);
        Big(&c, RB_RECENT);
        Separator(&c);
        Big(&c, RB_SAVE);
        Big(&c, RB_SAVE_AS);
        Separator(&c);
        Big(&c, RB_EXPORT_PDF);
        SmallColumn(&c, (RibbonItem[]){ RB_PNG_HD, RB_PNG_FULLHD, RB_PNG_2K }, 3);
        Separator(&c);
        SmallColumn(&c, (RibbonItem[]){ RB_CROP_EXPORT, RB_COPY_IMAGE }, 2);
        return c.x;
    }
    if (tab == RIBBON_TAB_OPTIONS) {
        Big(&c, RB_PAGE_A5);
        Big(&c, RB_PAGE_A4);
        Big(&c, RB_PAGE_A3);
        Separator(&c);
        Big(&c, RB_ARROW_OPEN);
        Big(&c, RB_ARROW_CLOSED);
        Separator(&c);
        Big(&c, RB_THEME_LIGHT);
        Big(&c, RB_THEME_DARK);
        Separator(&c);
        UiSizeBlock(&c);
        Separator(&c);
        SmallColumn(&c, (RibbonItem[]){ RB_GRID, RB_MAGNET, RB_SHRINK }, 3);
        return c.x;
    }
    if (tab == RIBBON_TAB_EXT) {   // un grupo por extensión: su nombre y sus controles
        int t = 0, n = 0, ch = 0;
        for (int g = 0; g < r->extGroupCount; g++) {
            if (g > 0) Separator(&c);
            GroupName(&c, g);
            for (int k = 0; k < r->extGroupToggles[g] && t < r->extCount; k++) Big(&c, (RibbonItem)(RB_EXT_0 + t++));
            for (int k = 0; k < r->extGroupChoices[g] && ch < r->extChoiceCount; k++, ch++)
                ExtChoiceBlock(&c, ch, r->extChoiceOptions[ch], r->extChoiceOptionCount[ch]);
            for (int k = 0; k < r->extGroupNumbers[g] && n < r->extNumCount; k++) ExtNumberBlock(&c, n++);
        }
        return c.x;
    }
    if (tab == RIBBON_TAB_HELP) {
        Big(&c, RB_SHORTCUTS);
        Big(&c, RB_ABOUT);
        return c.x;
    }
    if (tab != RIBBON_TAB_HOME) return c.x;

    Big(&c, RB_UNDO);
    Big(&c, RB_REDO);
    Separator(&c);
    Big(&c, RB_PASTE);
    SmallColumn(&c, (RibbonItem[]){ RB_CUT, RB_COPY, RB_DUPLICATE }, 3);
    Separator(&c);
    Big(&c, RB_SELECT);
    Big(&c, RB_HAND);
    Separator(&c);
    Big(&c, RB_DELETE);
    Separator(&c);
    FontBlock(&c);
    Separator(&c);
    SizeBlock(&c);
    Separator(&c);
    SmallColumn(&c, (RibbonItem[]){ RB_UL_SOLID, RB_UL_DASHED }, 2);
    Separator(&c);
    SmallColumn(&c, (RibbonItem[]){ RB_DOUBLE, RB_ARROW, RB_ORTHO }, 3);
    SmallColumnRows(&c, (RibbonItem[]){ RB_CONN_RESET }, 1, 3);
    Separator(&c);
    AlignBlock(&c);
    Separator(&c);
    SmallColumn(&c, (RibbonItem[]){ RB_GRID, RB_MAGNET, RB_SHRINK }, 3);
    return c.x;
}

static float MaxScroll(const Ribbon *r)
{
    float extra = r->contentWidth + 8.0f - r->area.width;
    return (extra > 0.0f) ? extra : 0.0f;
}

// Si los botones no caben a lo ancho (ventana estrecha o interfaz grande), la barra se
// desplaza: con la rueda encima de ella o con las flechas de los lados
static void ComputeLayout(Ribbon *r, Rectangle area, int tab)
{
    if (tab != r->tab) r->scrollX = 0.0f;   // otra pestaña: desde el principio
    float end = PlaceItems(r, area, tab);
    r->contentWidth = end + r->scrollX - area.x;
    float max = MaxScroll(r), clamped = (r->scrollX > max) ? max : (r->scrollX < 0.0f) ? 0.0f : r->scrollX;
    if (clamped != r->scrollX) {   // (por ejemplo, la ventana se ha ensanchado)
        r->scrollX = clamped;
        PlaceItems(r, area, tab);
    }
}

// Flechas de los lados (solo si hay botones ocultos por ese lado)
static bool ScrollArrow(const Ribbon *r, int side, Rectangle *out)
{
    float max = MaxScroll(r);
    if (side < 0 ? r->scrollX <= 0.5f : r->scrollX >= max - 0.5f) return false;
    Rectangle a = r->area;
    *out = (side < 0) ? (Rectangle){ a.x, a.y + 4.0f, SCROLL_ARROW_W, a.height - 8.0f }
                      : (Rectangle){ a.x + a.width - SCROLL_ARROW_W, a.y + 4.0f, SCROLL_ARROW_W, a.height - 8.0f };
    return true;
}

static bool IsVisible(const Ribbon *r, int id) { return r->rects[id].width > 0.0f; }

static RibbonItem ItemAt(const Ribbon *r, Vector2 p)
{
    for (int id = 0; id < RB_COUNT; id++)
        if (IsVisible(r, id) && CheckCollisionPointRec(p, r->rects[id])) return (RibbonItem)id;
    return RB_NONE;
}

// ---------- Funciones públicas ----------

void RibbonInit(Ribbon *r)
{
    *r = (Ribbon){ 0 };
    r->input.digitsOnly = true;
    r->hover   = RB_NONE;
    r->held    = RB_NONE;
    r->editing = RB_NONE;
}

bool RibbonIsTyping(const Ribbon *r) { return r->input.active; }

// Deja de escribir en el campo (sin aplicar nada)
static void RibbonCancelTyping(Ribbon *r)
{
    TextInputCancel(&r->input);
    r->editing = RB_NONE;
}

static void BeginField(Ribbon *r, RibbonItem id, const RibbonState *st)
{
    char current[16];
    FieldText(id, st, current, sizeof current);
    r->input.decimal   = (id != RB_FONT_FIELD);
    r->input.maxLength = (id == RB_FONT_FIELD) ? 2 : 5;
    r->editing = id;
    TextInputBegin(&r->input, current);
}

void RibbonSetExtensionToggles(Ribbon *r, const char *const *labels, const char *const *tooltips, int count)
{
    if (count > RIBBON_EXT_MAX) count = RIBBON_EXT_MAX;
    for (int i = 0; i < count; i++) {
        r->extLabels[i]   = labels[i]   ? labels[i]   : "";
        r->extTooltips[i] = tooltips[i] ? tooltips[i] : "";
    }
    r->extCount = count;
}

void RibbonSetExtensionChoices(Ribbon *r, const char *const *labels, const char *const *tooltips, int count)
{
    if (count > RIBBON_EXTCHOICE_MAX) count = RIBBON_EXTCHOICE_MAX;
    for (int i = 0; i < count; i++) {
        r->extChoiceLabels[i]   = labels[i]   ? labels[i]   : "";
        r->extChoiceTooltips[i] = tooltips[i] ? tooltips[i] : "";
    }
    r->extChoiceCount = count;
}

void RibbonSetExtensionChoiceOptions(Ribbon *r, int index, const char *const *options, int count)
{
    if (index < 0 || index >= RIBBON_EXTCHOICE_MAX) return;
    if (count > RIBBON_CHOICE_OPTIONS_MAX) count = RIBBON_CHOICE_OPTIONS_MAX;
    for (int k = 0; k < count; k++) r->extChoiceOptions[index][k] = options[k] ? options[k] : "";
    r->extChoiceOptionCount[index] = count;
}

void RibbonSetExtensionGroups(Ribbon *r, const char *const *names, const int *toggles,
                              const int *numbers, const int *choices, int count)
{
    if (count > RIBBON_EXTGROUP_MAX) count = RIBBON_EXTGROUP_MAX;
    for (int g = 0; g < count; g++) {
        r->extGroupNames[g]   = names[g] ? names[g] : "";
        r->extGroupToggles[g] = toggles[g];
        r->extGroupNumbers[g] = numbers[g];
        r->extGroupChoices[g] = choices[g];
    }
    r->extGroupCount = count;
}

void RibbonSetExtensionNumbers(Ribbon *r, const char *const *labels, const char *const *tooltips, int count)
{
    if (count > RIBBON_EXTNUM_MAX) count = RIBBON_EXTNUM_MAX;
    for (int i = 0; i < count; i++) {
        r->extNumLabels[i]   = labels[i]   ? labels[i]   : "";
        r->extNumTooltips[i] = tooltips[i] ? tooltips[i] : "";
    }
    r->extNumCount = count;
}

RibbonAction RibbonUpdate(Ribbon *r, Rectangle area, int tab, const RibbonState *state)
{
    RibbonAction action = { RB_NONE, 0.0f };
    if (tab != RIBBON_TAB_HOME && r->input.active) RibbonCancelTyping(r);
    ComputeLayout(r, area, tab);

    Vector2    mouse = GetMousePosition();

    // Barra más ancha que la ventana: rueda encima (vertical u horizontal) o flechas de los lados
    if (MaxScroll(r) > 0.0f && CheckCollisionPointRec(mouse, area)) {
        Vector2 wheel = ScrollGetMove();
        float   move  = -(wheel.x + wheel.y) * SCROLL_STEP;
        Rectangle arrow;
        for (int side = -1; side <= 1; side += 2)
            if (ScrollArrow(r, side, &arrow) && CheckCollisionPointRec(mouse, arrow) &&
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                move = side * SCROLL_CLICK;
        if (move != 0.0f) {
            r->scrollX += move;
            ComputeLayout(r, area, tab);   // (ajusta el desplazamiento a lo que hay)
        }
    }
    Rectangle  arrowL, arrowR;
    bool       onArrow = (ScrollArrow(r, -1, &arrowL) && CheckCollisionPointRec(mouse, arrowL)) ||
                         (ScrollArrow(r, +1, &arrowR) && CheckCollisionPointRec(mouse, arrowR));
    RibbonItem over  = (CheckCollisionPointRec(mouse, area) && !onArrow) ? ItemAt(r, mouse) : RB_NONE;

    // Ayuda: se cuenta el tiempo que el ratón lleva sobre el mismo botón
    if (over != r->hover) { r->hover = over; r->hoverStart = GetTime(); }

    // Escribiendo en un campo: Enter lo aplica, Esc o un clic fuera lo cancela
    if (r->input.active) {
        TextInputResult res = TextInputUpdate(&r->input);
        if (res == TEXTINPUT_CONFIRMED) {
            if (r->input.length > 0) {
                action.item  = r->editing;
                action.value = TextInputValue(&r->input);
            }
            r->editing = RB_NONE;
            return action;
        }
        if (res == TEXTINPUT_CANCELLED) r->editing = RB_NONE;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && over != r->editing) RibbonCancelTyping(r);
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
    if (ITEMS[over].kind == KIND_FIELD) {
        if (!r->input.active) BeginField(r, over, state);
        return action;
    }
    if (over == RB_FONT_MINUS || over == RB_FONT_PLUS || IsExtNumber(over)) {
        r->held       = over;
        r->nextRepeat = GetTime() + REPEAT_DELAY;
    }
    action.item = over;
    return action;
}

// ---------- Iconos ----------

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
    const float fingerX[4]   = { 3.0f, 6.5f, 10.0f, 13.5f };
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

static void PasteIcon(Rectangle b, Color col)
{
    // Tablilla con pinza y una hoja delante
    DrawRectangleLinesEx((Rectangle){ b.x + 3, b.y + 3, 13, 17 }, 1.4f, col);
    DrawRectangleRec((Rectangle){ b.x + 6.5f, b.y + 1, 6, 4 }, col);
    DrawRectangleRec((Rectangle){ b.x + 10, b.y + 9, 10, 12 }, COL_PANEL);
    DrawRectangleLinesEx((Rectangle){ b.x + 10, b.y + 9, 10, 12 }, 1.3f, col);
}

static void OrthoIcon(Rectangle b, Color col)
{
    // Escalón: proporcional al tamaño de la caja (sirve para iconos grandes y pequeños)
    float w = b.width, h = b.height;
    Vector2 p[4] = { { b.x + 0.05f * w, b.y + 0.78f * h }, { b.x + 0.48f * w, b.y + 0.78f * h },
                     { b.x + 0.48f * w, b.y + 0.22f * h }, { b.x + 0.95f * w, b.y + 0.22f * h } };
    for (int i = 0; i < 3; i++) DrawLineEx(p[i], p[i + 1], 1.4f, col);
}

// Iconos pequeños (caja de SMALL_ICON × SMALL_ICON)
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

static void LetterAllIcon(Rectangle b, Color col)
{
    DrawRectangleLinesEx((Rectangle){ b.x + 2, b.y + 1, 12, 14 }, 1.1f, col);
    float w = MeasureUiText("Aa", 9);
    DrawUiText("Aa", b.x + 8 - w / 2, b.y + 4, 9, col);
}

static void SameSizeIcon(Rectangle b, Color col)
{
    // Dos cajas iguales con una marca "=" entre ellas
    DrawRectangleLinesEx((Rectangle){ b.x, b.y + 4, 6, 8 }, 1.1f, col);
    DrawRectangleLinesEx((Rectangle){ b.x + 10, b.y + 4, 6, 8 }, 1.1f, col);
    DrawLineEx((Vector2){ b.x + 7, b.y + 7 }, (Vector2){ b.x + 9, b.y + 7 }, 1.0f, col);
    DrawLineEx((Vector2){ b.x + 7, b.y + 9 }, (Vector2){ b.x + 9, b.y + 9 }, 1.0f, col);
}

static void NewFileIcon(Rectangle b, Color col)
{
    // Hoja con la esquina doblada
    Vector2 p[5] = { { b.x + 4, b.y + 1 }, { b.x + 13, b.y + 1 }, { b.x + 18, b.y + 6 },
                     { b.x + 18, b.y + 21 }, { b.x + 4, b.y + 21 } };
    GfxStrokePolygon(p, 5, 1.4f, col);
    DrawLineEx((Vector2){ b.x + 13, b.y + 1 }, (Vector2){ b.x + 13, b.y + 6 }, 1.2f, col);
    DrawLineEx((Vector2){ b.x + 13, b.y + 6 }, (Vector2){ b.x + 18, b.y + 6 }, 1.2f, col);
}

static void FolderIcon(Rectangle b, Color col)
{
    Vector2 p[6] = { { b.x + 1, b.y + 4 }, { b.x + 8, b.y + 4 }, { b.x + 10, b.y + 6.5f },
                     { b.x + 21, b.y + 6.5f }, { b.x + 21, b.y + 19 }, { b.x + 1, b.y + 19 } };
    GfxStrokePolygon(p, 6, 1.4f, col);
    DrawLineEx((Vector2){ b.x + 1, b.y + 9.5f }, (Vector2){ b.x + 21, b.y + 9.5f }, 1.2f, col);
}

// Pantalla: un monitor con su pie
static void MonitorIcon(Rectangle b, Color col)
{
    DrawRectangleLinesEx((Rectangle){ b.x + 1, b.y + 2, 14, 9.5f }, 1.3f, col);
    DrawLineEx((Vector2){ b.x + 8, b.y + 11.5f }, (Vector2){ b.x + 8, b.y + 14 }, 1.3f, col);
    DrawLineEx((Vector2){ b.x + 4.5f, b.y + 14.3f }, (Vector2){ b.x + 11.5f, b.y + 14.3f }, 1.3f, col);
}

// Restablecer: arco casi completo con una punta de flecha en un extremo (como "volver a empezar")
static void ResetIcon(Rectangle b, Color col)
{
    Vector2 c = { b.x + 8, b.y + 8.5f };
    DrawRing(c, 5.0f, 6.3f, -40, 250, 30, col);
    // Punta en el extremo de -40° (arriba a la derecha), apuntando hacia el hueco de arriba
    float   a   = -40.0f * DEG2RAD;
    Vector2 end = { c.x + cosf(a) * 5.65f, c.y + sinf(a) * 5.65f };
    Vector2 d   = { sinf(a), -cosf(a) };   // tangente, hacia el hueco
    Vector2 n   = { -d.y, d.x };
    Vector2 tip = { end.x + d.x * 1.2f, end.y + d.y * 1.2f };
    Vector2 w1  = { tip.x - d.x * 2.6f + n.x * 2.6f, tip.y - d.y * 2.6f + n.y * 2.6f };
    Vector2 w2  = { tip.x - d.x * 2.6f - n.x * 2.6f, tip.y - d.y * 2.6f - n.y * 2.6f };
    DrawLineEx(w1, tip, 1.4f, col);
    DrawLineEx(w2, tip, 1.4f, col);
}

// Reloj: esfera y dos agujas
static void ClockIcon(Rectangle b, Color col)
{
    Vector2 c = { b.x + 11, b.y + 11 };
    DrawRing(c, 8.3f, 9.7f, 0, 360, 40, col);
    DrawLineEx(c, (Vector2){ c.x, c.y - 5.5f }, 1.5f, col);
    DrawLineEx(c, (Vector2){ c.x + 4.0f, c.y + 2.0f }, 1.5f, col);
    DrawCircleV(c, 1.3f, col);
}

static void FloppyIcon(Rectangle b, bool saveAs, Color col)
{
    float x = b.x + 2, y = b.y + 2, s = 18;
    Vector2 p[5] = { { x, y }, { x + s - 4, y }, { x + s, y + 4 }, { x + s, y + s }, { x, y + s } };
    GfxStrokePolygon(p, 5, 1.4f, col);
    DrawRectangleLinesEx((Rectangle){ x + 4, y, 8, 5.5f }, 1.1f, col);          // chapa de arriba
    DrawRectangleLinesEx((Rectangle){ x + 3.5f, y + 10, 11, 8 }, 1.1f, col);   // etiqueta
    if (saveAs) {   // lápiz pequeño encima: "con otro nombre"
        DrawRectangleRec((Rectangle){ x + 9, y + 9, 12, 12 }, COL_PANEL);
        DrawLineEx((Vector2){ x + 11, y + 19 }, (Vector2){ x + 19.5f, y + 10.5f }, 2.6f, col);
        DrawLineEx((Vector2){ x + 10, y + 20 }, (Vector2){ x + 11, y + 19 }, 1.2f, col);
    }
}

static void PdfIcon(Rectangle b, Color col)
{
    Vector2 p[5] = { { b.x + 4, b.y + 1 }, { b.x + 13, b.y + 1 }, { b.x + 18, b.y + 6 },
                     { b.x + 18, b.y + 21 }, { b.x + 4, b.y + 21 } };
    GfxStrokePolygon(p, 5, 1.4f, col);
    DrawRectangleRec((Rectangle){ b.x + 1, b.y + 10, 17, 8 }, col);
    DrawUiText("PDF", b.x + 2.5f, b.y + 10.5f, 8, COL_PANEL);
}

static void PictureIcon(Rectangle b, Color col)
{
    // Marco con una montaña y un sol (imagen)
    DrawRectangleLinesEx((Rectangle){ b.x + 1, b.y + 2, 14, 12 }, 1.1f, col);
    Vector2 m[3] = { { b.x + 2.5f, b.y + 12.5f }, { b.x + 7, b.y + 7 }, { b.x + 11, b.y + 12.5f } };
    GfxStrokePolygon(m, 3, 1.0f, col);
    DrawCircleV((Vector2){ b.x + 11, b.y + 6 }, 1.5f, col);
}

// Alinear: una línea guía y dos barras de distinto largo pegadas a ella (en horizontal:
// guía vertical; 'where' 0 = izquierda/arriba, 1 = centro, 2 = derecha/abajo)
static void AlignIcon(Rectangle b, bool horizontal, int where, Color col)
{
    float lens[2] = { 13.0f, 8.0f };
    for (int i = 0; i < 2; i++) {
        float len = lens[i], start;
        if (where == 0)      start = 2.0f;
        else if (where == 1) start = 8.0f - len / 2;
        else                 start = 14.0f - len;
        Rectangle bar = horizontal ? (Rectangle){ b.x + start, b.y + 3.0f + i * 6.5f, len, 4.0f }
                                   : (Rectangle){ b.x + 3.0f + i * 6.5f, b.y + start, 4.0f, len };
        DrawRectangleRec(bar, col);
    }
    float g = (where == 0) ? 1.0f : (where == 1) ? 8.0f : 15.0f;
    if (horizontal) DrawLineEx((Vector2){ b.x + g, b.y }, (Vector2){ b.x + g, b.y + 16 }, 1.2f, col);
    else            DrawLineEx((Vector2){ b.x, b.y + g }, (Vector2){ b.x + 16, b.y + g }, 1.2f, col);
}

// Repartir: tres bloques con el mismo hueco entre ellos, y dos topes en los extremos
static void DistributeIcon(Rectangle b, bool horizontal, Color col)
{
    for (int i = 0; i < 3; i++) {
        Rectangle box = horizontal ? (Rectangle){ b.x + 2.0f + i * 4.6f, b.y + 4.0f + (i == 1 ? 2.0f : 0.0f), 2.8f, i == 1 ? 6.0f : 10.0f }
                                   : (Rectangle){ b.x + 4.0f + (i == 1 ? 2.0f : 0.0f), b.y + 2.0f + i * 4.6f, i == 1 ? 6.0f : 10.0f, 2.8f };
        DrawRectangleRec(box, col);
    }
    if (horizontal) {
        DrawLineEx((Vector2){ b.x + 0.5f, b.y + 1 }, (Vector2){ b.x + 0.5f, b.y + 15 }, 1.0f, col);
        DrawLineEx((Vector2){ b.x + 15.5f, b.y + 1 }, (Vector2){ b.x + 15.5f, b.y + 15 }, 1.0f, col);
    } else {
        DrawLineEx((Vector2){ b.x + 1, b.y + 0.5f }, (Vector2){ b.x + 15, b.y + 0.5f }, 1.0f, col);
        DrawLineEx((Vector2){ b.x + 1, b.y + 15.5f }, (Vector2){ b.x + 15, b.y + 15.5f }, 1.0f, col);
    }
}

// Recortar: dos escuadras cruzadas (como la herramienta de recorte de los editores de fotos)
static void CropIcon(Rectangle b, Color col)
{
    DrawLineEx((Vector2){ b.x + 4, b.y + 1 },  (Vector2){ b.x + 4, b.y + 12 },  1.3f, col);
    DrawLineEx((Vector2){ b.x + 1, b.y + 4 },  (Vector2){ b.x + 12, b.y + 4 },  1.3f, col);
    DrawLineEx((Vector2){ b.x + 12, b.y + 4 }, (Vector2){ b.x + 12, b.y + 15 }, 1.3f, col);
    DrawLineEx((Vector2){ b.x + 4, b.y + 12 }, (Vector2){ b.x + 15, b.y + 12 }, 1.3f, col);
}

// Copiar imagen: dos hojas, la de delante con una montaña
static void CopyPictureIcon(Rectangle b, Color col)
{
    DrawRectangleLinesEx((Rectangle){ b.x + 1, b.y + 1, 10, 9 }, 1.0f, col);
    DrawRectangleRec((Rectangle){ b.x + 4, b.y + 4, 11, 10 }, COL_PANEL);
    DrawRectangleLinesEx((Rectangle){ b.x + 4, b.y + 4, 11, 10 }, 1.1f, col);
    Vector2 m[3] = { { b.x + 5.5f, b.y + 12.5f }, { b.x + 9, b.y + 8 }, { b.x + 12.5f, b.y + 12.5f } };
    GfxStrokePolygon(m, 3, 1.0f, col);
}

static void GridIcon(Rectangle b, Color col)
{
    for (int i = 0; i < 4; i++) {
        float t = 1.5f + i * 4.3f;
        DrawLineEx((Vector2){ b.x + t, b.y + 1.5f }, (Vector2){ b.x + t, b.y + 14.5f }, 1.0f, col);
        DrawLineEx((Vector2){ b.x + 1.5f, b.y + t }, (Vector2){ b.x + 14.5f, b.y + t }, 1.0f, col);
    }
}

static void MagnetIcon(Rectangle b, Color col)
{
    // Imán en forma de U (de lado), con los extremos marcados
    Vector2 c = { b.x + 7, b.y + 8 };
    Vector2 prev = { 0 };
    for (int i = 0; i <= 10; i++) {
        float   a = RB_PI / 2 + RB_PI * (float)i / 10.0f;   // media vuelta por la izquierda
        Vector2 p = { c.x + cosf(a) * 5.5f, c.y + sinf(a) * 5.5f };
        if (i > 0) DrawLineEx(prev, p, 2.4f, col);
        prev = p;
    }
    DrawLineEx((Vector2){ c.x, c.y - 5.5f }, (Vector2){ c.x + 7, c.y - 5.5f }, 2.4f, col);
    DrawLineEx((Vector2){ c.x, c.y + 5.5f }, (Vector2){ c.x + 7, c.y + 5.5f }, 2.4f, col);
    DrawRectangleRec((Rectangle){ c.x + 5, c.y - 7, 2.5f, 3 }, COL_PANEL);
    DrawRectangleRec((Rectangle){ c.x + 5, c.y + 4, 2.5f, 3 }, COL_PANEL);
}

static void ShrinkTextIcon(Rectangle b, Color col)
{
    DrawUiText("A", b.x + 1, b.y + 1, 13, col);
    DrawUiText("a", b.x + 9, b.y + 5, 9, col);
}

static void UnderlineIcon(Rectangle b, bool dashed, Color col)
{
    float w = MeasureUiText("abc", 11);
    float x = b.x + (b.width - w) / 2;
    DrawUiText("abc", x, b.y + 1, 11, col);
    Vector2 a = { x, b.y + 14 }, e = { x + w, b.y + 14 };
    if (dashed) GfxDashedLine(a, e, 1.2f, 2.5f, 1.5f, col);
    else        DrawLineEx(a, e, 1.2f, col);
}

// Hoja horizontal con el tamaño relativo de A5, A4 o A3 (cada una es √2 veces la anterior)
static void PageIcon(Rectangle b, PageSize page, Color col)
{
    float w = (page == PAGE_A3) ? 22.0f : (page == PAGE_A4) ? 15.6f : 11.0f;
    float h = w / 1.41421356f;
    Rectangle r = { b.x + (b.width - w) / 2, b.y + b.height - h - 1.0f, w, h };   // apoyadas abajo
    DrawRectangleLinesEx(r, 1.3f, col);
}

// Línea con la punta abierta (dos trazos) o cerrada (triángulo relleno)
static void ArrowHeadIcon(Rectangle b, bool closed, Color col)
{
    float   y   = b.y + b.height / 2;
    Vector2 tip = { b.x + b.width - 1.0f, y };
    Vector2 v[3] = { { tip.x - 8.0f, y - 5.0f }, tip, { tip.x - 8.0f, y + 5.0f } };
    DrawLineEx((Vector2){ b.x + 1.0f, y }, (Vector2){ closed ? tip.x - 7.0f : tip.x, y }, 1.4f, col);
    if (closed) {
        GfxFillPolygon(v, 3, col);
        GfxStrokePolygon(v, 3, 1.2f, col);
    } else {
        GfxPolyline(v, 3, 1.4f, col);
    }
}

static void SunIcon(Rectangle b, Color col)
{
    Vector2 c = { b.x + b.width / 2, b.y + b.height / 2 };
    DrawCircleLinesV(c, 4.5f, col);
    DrawCircleLinesV(c, 4.0f, col);
    for (int i = 0; i < 8; i++) {
        float a = RB_PI * (float)i / 4.0f;
        DrawLineEx((Vector2){ c.x + cosf(a) * 7.0f, c.y + sinf(a) * 7.0f },
                   (Vector2){ c.x + cosf(a) * 10.0f, c.y + sinf(a) * 10.0f }, 1.4f, col);
    }
}

// Luna creciente: borde de un círculo menos otro igual desplazado (contorno cerrado)
static void MoonIcon(Rectangle b, Color col)
{
    Vector2 c = { b.x + b.width / 2 - 1.0f, b.y + b.height / 2 };
    const float R = 9.0f, d = 7.0f;               // radio y desplazamiento del círculo que "muerde"
    float  half = acosf(d / (2.0f * R));          // ángulo de los cuernos
    float  tilt = -RB_PI / 6.0f;                  // la abertura mira arriba a la derecha
    Vector2 p[34];
    int n = 0;
    for (int i = 0; i <= 16; i++) {               // arco de fuera (por la izquierda)
        float a = half + (2.0f * RB_PI - 2.0f * half) * (float)i / 16.0f + tilt;
        p[n++] = (Vector2){ c.x + cosf(a) * R, c.y + sinf(a) * R };
    }
    Vector2 o = { c.x + cosf(tilt) * d, c.y + sinf(tilt) * d };   // centro del que muerde
    float inner = RB_PI - half;                   // su arco de dentro, de vuelta
    for (int i = 1; i < 16; i++) {
        float a = RB_PI + inner - 2.0f * inner * (float)i / 16.0f + tilt;
        p[n++] = (Vector2){ o.x + cosf(a) * R, o.y + sinf(a) * R };
    }
    GfxStrokePolygon(p, n, 1.4f, col);
}

// Pieza de puzle (interruptores de las extensiones)
static void PuzzleIcon(Rectangle b, Color col)
{
    Rectangle body = { b.x + 4, b.y + 7, 14, 14 };
    DrawRectangleRoundedLinesEx(body, 0.2f, 4, 1.4f, col);
    DrawCircleV((Vector2){ body.x + body.width / 2, body.y - 1.5f }, 3.2f, col);           // saliente de arriba
    DrawCircleV((Vector2){ body.x + body.width + 1.5f, body.y + body.height / 2 }, 3.2f, col);   // y de la derecha
}

// Teclado: marco redondeado con dos filas de teclas y la barra espaciadora
static void KeyboardIcon(Rectangle b, Color col)
{
    Rectangle k = { b.x, b.y + 5, b.width, b.height - 9 };
    DrawRectangleRoundedLinesEx(k, 0.25f, 4, 1.3f, col);
    for (int row = 0; row < 2; row++)
        for (int i = 0; i < 5; i++)
            DrawRectangleRec((Rectangle){ k.x + 3.0f + i * 3.6f + row * 1.2f, k.y + 3.0f + row * 3.6f, 2.0f, 2.0f }, col);
    DrawRectangleRec((Rectangle){ k.x + 6.0f, k.y + k.height - 4.5f, k.width - 12.0f, 1.8f }, col);
}

// Información: círculo con una "i"
static void InfoIcon(Rectangle b, Color col)
{
    Vector2 c = { b.x + b.width / 2, b.y + b.height / 2 };
    DrawCircleLinesV(c, 9.5f, col);
    DrawCircleLinesV(c, 9.0f, col);
    DrawCircleV((Vector2){ c.x, c.y - 4.5f }, 1.4f, col);
    DrawLineEx((Vector2){ c.x, c.y - 1.5f }, (Vector2){ c.x, c.y + 5.5f }, 2.0f, col);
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
        case RB_FONT_ALL:  LetterAllIcon(box, col);     break;
        case RB_SAME_SIZE: SameSizeIcon(box, col);      break;
        case RB_UL_SOLID:  UnderlineIcon(box, false, col); break;
        case RB_UL_DASHED: UnderlineIcon(box, true, col);  break;
        case RB_DOUBLE:    ConnKindDrawIcon(CONN_KIND_DOUBLE, box, col); break;
        case RB_ARROW:     ConnKindDrawIcon(CONN_KIND_ARROW, box, col);  break;
        case RB_ORTHO:     OrthoIcon(box, col); break;
        case RB_GRID:      GridIcon(box, col); break;
        case RB_NEW:       NewFileIcon(box, col); break;
        case RB_OPEN:      FolderIcon(box, col); break;
        case RB_RECENT:    ClockIcon(box, col); break;
        case RB_CONN_RESET: ResetIcon(box, col); break;
        case RB_SAVE:      FloppyIcon(box, false, col); break;
        case RB_SAVE_AS:   FloppyIcon(box, true, col); break;
        case RB_EXPORT_PDF: PdfIcon(box, col); break;
        case RB_PNG_HD:
        case RB_PNG_FULLHD:
        case RB_PNG_2K:    PictureIcon(box, col); break;
        case RB_CROP_EXPORT: CropIcon(box, col); break;
        case RB_ALIGN_LEFT:   AlignIcon(box, true,  0, col); break;
        case RB_ALIGN_CENTER: AlignIcon(box, true,  1, col); break;
        case RB_ALIGN_RIGHT:  AlignIcon(box, true,  2, col); break;
        case RB_ALIGN_TOP:    AlignIcon(box, false, 0, col); break;
        case RB_ALIGN_MIDDLE: AlignIcon(box, false, 1, col); break;
        case RB_ALIGN_BOTTOM: AlignIcon(box, false, 2, col); break;
        case RB_DISTRIBUTE_H: DistributeIcon(box, true,  col); break;
        case RB_DISTRIBUTE_V: DistributeIcon(box, false, col); break;
        case RB_COPY_IMAGE:  CopyPictureIcon(box, col); break;
        case RB_MAGNET:    MagnetIcon(box, col); break;
        case RB_SHRINK:    ShrinkTextIcon(box, col); break;
        case RB_PAGE_A5:   PageIcon(box, PAGE_A5, col); break;
        case RB_PAGE_A4:   PageIcon(box, PAGE_A4, col); break;
        case RB_PAGE_A3:   PageIcon(box, PAGE_A3, col); break;
        case RB_ARROW_OPEN:   ArrowHeadIcon(box, false, col); break;
        case RB_ARROW_CLOSED: ArrowHeadIcon(box, true, col);  break;
        case RB_THEME_LIGHT:  SunIcon(box, col);  break;
        case RB_THEME_DARK:   MoonIcon(box, col); break;
        case RB_UI_AUTO:      MonitorIcon(box, col); break;
        case RB_SHORTCUTS:    KeyboardIcon(box, col); break;
        case RB_EXT_0: case RB_EXT_1: case RB_EXT_2: case RB_EXT_3:
        case RB_EXT_4: case RB_EXT_5: case RB_EXT_6: case RB_EXT_7:
            PuzzleIcon(box, col);
            break;
        case RB_ABOUT:        InfoIcon(box, col); break;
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

static void DrawField(const Ribbon *r, RibbonItem id, const RibbonState *st, bool enabled)
{
    Rectangle f = r->rects[id];
    int fs = FIELD_FONT;

    // Nombre delante (An., Al.) y unidad detrás (mm)
    Color labelCol = enabled ? COL_TEXT : COL_DISABLED;
    if (ITEMS[id].label != NULL) {
        float lw = MeasureUiText(ITEMS[id].label, LABEL_FONT);
        DrawUiText(ITEMS[id].label, f.x - lw - 4, f.y + (f.height - LABEL_FONT) / 2, LABEL_FONT, labelCol);
        DrawUiText("mm", f.x + f.width + 4, f.y + (f.height - LABEL_FONT) / 2, LABEL_FONT, labelCol);
    }

    if (r->input.active && r->editing == id) {
        const TextInput *in = &r->input;
        DrawRectangleRounded(f, 0.2f, 6, COL_FIELD);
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

    DrawRectangleRounded(f, 0.2f, 6, enabled ? COL_FIELD : COL_PANEL);
    DrawRectangleRoundedLinesEx(f, 0.2f, 6, 1.0f, COL_PANEL_BORDER);
    if (enabled) {   // valores distintos: el campo se queda vacío
        char text[16];
        FieldText(id, st, text, sizeof text);
        DrawCentered(text, f, fs, COL_TEXT);
    }
}

// Caja de un desplegable: la opción elegida y una flecha hacia abajo (también la usa la lista
// desplegada, para dibujar la caja como abierta)
void RibbonDrawChoiceBox(Rectangle box, const char *text, bool enabled, bool hovered, bool open)
{
    Color fill = !enabled ? COL_PANEL : (hovered && !open ? COL_HOVER : COL_FIELD);
    UiDrawPanel(box, fill, open ? COL_ACCENT : COL_PANEL_BORDER, 4.0f);
    char shown[64];
    UiEllipsize(text, LABEL_FONT, box.width - CHOICE_ARROW_W - 10.0f, shown, sizeof shown);
    DrawUiText(shown, box.x + 8.0f, box.y + (box.height - LABEL_FONT) / 2, LABEL_FONT, enabled ? COL_TEXT : COL_DISABLED);
    float cx = box.x + box.width - CHOICE_ARROW_W / 2 - 2.0f, cy = box.y + box.height / 2;
    float d = open ? -1.0f : 1.0f;   // abierta: la flecha apunta hacia arriba
    Color arrow = enabled ? COL_TEXT_MUTED : COL_DISABLED;
    DrawLineEx((Vector2){ cx - 4.0f, cy - 2.0f * d }, (Vector2){ cx, cy + 2.0f * d }, 1.5f, arrow);
    DrawLineEx((Vector2){ cx, cy + 2.0f * d }, (Vector2){ cx + 4.0f, cy - 2.0f * d }, 1.5f, arrow);
}

// Flechas de desplazamiento (encima de los botones que tapan)
static void DrawScrollArrows(const Ribbon *r)
{
    Vector2 mouse = GetMousePosition();
    for (int side = -1; side <= 1; side += 2) {
        Rectangle box;
        if (!ScrollArrow(r, side, &box)) continue;
        UiDrawPanel(box, CheckCollisionPointRec(mouse, box) ? COL_HOVER : COL_PANEL, COL_PANEL_BORDER, 4.0f);
        float cx = box.x + box.width / 2, cy = box.y + box.height / 2, d = 3.5f * (float)side;
        DrawLineEx((Vector2){ cx - d, cy - 6 }, (Vector2){ cx + d, cy }, 1.6f, COL_TEXT);
        DrawLineEx((Vector2){ cx + d, cy }, (Vector2){ cx - d, cy + 6 }, 1.6f, COL_TEXT);
    }
}

void RibbonDraw(const Ribbon *r, const RibbonState *state)
{
    Rectangle a = r->area;
    UiBeginScissor(a);

    for (int i = 0; i < r->separatorCount; i++)
        DrawLineEx((Vector2){ r->separators[i], a.y + 10 }, (Vector2){ r->separators[i], a.y + a.height - 10 },
                   1.0f, COL_PANEL_BORDER);

    Vector2 mouse = GetMousePosition();
    for (int id = 0; id < RB_COUNT; id++) {
        if (!IsVisible(r, id)) continue;   // botón de otra pestaña
        bool enabled, active;
        ItemStatus((RibbonItem)id, state, &enabled, &active);
        const ItemDef *d    = &ITEMS[id];
        Rectangle      rect = r->rects[id];
        Color          col  = active ? COL_ACCENT : (enabled ? COL_TEXT : COL_DISABLED);

        if (d->kind == KIND_FIELD) { DrawField(r, (RibbonItem)id, state, enabled); continue; }
        if (d->kind == KIND_CHOICE) {
            RibbonDrawChoiceBox(rect, state->extChoiceText[id - RB_EXTCHOICE_0], enabled,
                                CheckCollisionPointRec(mouse, rect), false);
            continue;
        }

        DrawButtonBack(rect, enabled, active, CheckCollisionPointRec(mouse, rect));
        switch (d->kind) {
            case KIND_STEP:
                DrawCentered(d->label, rect, 18, col);
                break;
            case KIND_ICON: {    // solo el icono, en el centro
                Rectangle icon = { rect.x + (rect.width - SMALL_ICON) / 2, rect.y + (rect.height - SMALL_ICON) / 2,
                                   SMALL_ICON, SMALL_ICON };
                DrawIcon((RibbonItem)id, icon, col);
                break;
            }
            case KIND_SMALL: {   // icono a la izquierda y nombre al lado
                Rectangle icon = { rect.x + 4, rect.y + (rect.height - SMALL_ICON) / 2, SMALL_ICON, SMALL_ICON };
                DrawIcon((RibbonItem)id, icon, col);
                DrawUiText(d->label, icon.x + SMALL_ICON + 5, rect.y + (rect.height - LABEL_FONT) / 2,
                           LABEL_FONT, col);
                break;
            }
            default: {           // grande: icono arriba y nombre debajo
                Rectangle icon = { rect.x + (rect.width - ICON_SIZE) / 2, rect.y + 6, ICON_SIZE, ICON_SIZE };
                DrawIcon((RibbonItem)id, icon, col);
                DrawCentered(LabelOf(r, (RibbonItem)id), (Rectangle){ rect.x, rect.y + 36, rect.width, 16 }, LABEL_FONT, col);
                break;
            }
        }
    }

    // Tamaño de la interfaz y ajustes numéricos de las extensiones: su nombre encima y el valor
    // entre − y +
    if (r->tab == RIBBON_TAB_OPTIONS) {
        DrawCentered("Tamaño de la interfaz", r->uiSizeLabel, LABEL_FONT, COL_TEXT);
        UiDrawPanel(r->uiSizeValue, COL_FIELD, COL_PANEL_BORDER, 4.0f);
        DrawCentered(state->uiSizeText, r->uiSizeValue, LABEL_FONT, state->uiAuto ? COL_TEXT_MUTED : COL_TEXT);
    }
    if (r->tab == RIBBON_TAB_EXT) {
        for (int i = 0; i < r->extNumCount; i++) {
            Color text = state->extNumEnabled[i] ? COL_TEXT : COL_DISABLED;
            DrawCentered(r->extNumLabels[i], r->extNumLabel[i], LABEL_FONT, text);
            UiDrawPanel(r->extNumValue[i], state->extNumEnabled[i] ? COL_FIELD : COL_PANEL, COL_PANEL_BORDER, 4.0f);
            DrawCentered(state->extNumText[i], r->extNumValue[i], LABEL_FONT, text);
        }
        for (int i = 0; i < r->extChoiceCount; i++)
            DrawCentered(r->extChoiceLabels[i], r->extChoiceLabel[i], LABEL_FONT,
                         state->extChoiceEnabled[i] ? COL_TEXT : COL_DISABLED);
        for (int g = 0; g < r->extGroupCount; g++) {   // nombre de cada extensión
            char lines[3][64];
            int  n = WrapName(r->extGroupNames[g], lines);
            Rectangle box = r->extGroupName[g];
            float y = box.y + (box.height - n * 15.0f) / 2;
            for (int i = 0; i < n; i++)
                DrawUiText(lines[i], box.x, y + i * 15.0f, LABEL_FONT, COL_TEXT_MUTED);
        }
    }

    DrawScrollArrows(r);
    UiEndScissor();
}

void RibbonDrawTooltip(const Ribbon *r)
{
    if (r->hover == RB_NONE || IsMouseButtonDown(MOUSE_BUTTON_LEFT) || r->input.active) return;
    if (GetTime() - r->hoverStart < TOOLTIP_DELAY) return;

    UiDrawTooltip(TooltipOf(r, r->hover), r->rects[r->hover].x, r->area.y + r->area.height + 4.0f);
}
