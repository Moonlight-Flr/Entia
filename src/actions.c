// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include "actions.h"
#include "settings.h"
#include "theme.h"
#include "recent.h"
#include "uiscale.h"
#include "appwindow.h"
#include "extensions.h"
#include "page.h"

RibbonState ActionsRibbonState(const History *history, Tool tool, const Selection *sel,
                           const Document *doc, const Clipboard *clipboard, bool helpOpen)
{
    RibbonState st = { 0 };
    st.canUndo      = HistoryCanUndo(history);
    st.canRedo      = HistoryCanRedo(history);
    st.tool         = tool;
    st.hasSelection = sel->count > 0;
    st.canPaste     = !ClipboardIsEmpty(clipboard);
    st.docShapes    = doc->count;
    st.docConns     = doc->connCount;
    st.grid         = SettingsGet()->grid;
    st.magnet       = SettingsGet()->magnet;
    st.shrinkText   = SettingsGet()->shrinkText;
    st.closedArrow  = SettingsGet()->closedArrow;
    st.dark         = SettingsGet()->darkMode;
    st.page         = doc->page;
    st.cropExport   = SettingsGet()->cropExport;
    st.helpOpen     = helpOpen;
    st.recentCount  = RecentCount();
    st.uiAuto       = SettingsGet()->uiScale == 0;
    st.uiCanDown    = AppWindowNextUiStep(-1) != 0;
    st.uiCanUp      = AppWindowNextUiStep(+1) != 0;
    snprintf(st.uiSizeText, sizeof st.uiSizeText, "%d%%", (int)(UiScale() * 100.0f + 0.5f));
    for (int i = 0; i < ExtensionsToggleCount() && i < RIBBON_EXT_MAX; i++) {
        st.extOn[i]            = ExtensionsToggleOn(i);
        st.extToggleEnabled[i] = ExtensionsToggleEnabled(i);
    }
    for (int i = 0; i < ExtensionsNumberCount() && i < RIBBON_EXTNUM_MAX; i++) {
        ExtensionsNumberText(i, st.extNumText[i], sizeof st.extNumText[i]);
        st.extNumCanDown[i] = ExtensionsNumberCanStep(i, -1);
        st.extNumCanUp[i]   = ExtensionsNumberCanStep(i, +1);
        st.extNumEnabled[i] = ExtensionsNumberEnabled(i);
    }
    for (int i = 0; i < ExtensionsChoiceCount() && i < RIBBON_EXTCHOICE_MAX; i++) {
        int sel = ExtensionsChoiceSelected(i);
        st.extChoiceEnabled[i] = ExtensionsChoiceEnabled(i);
        snprintf(st.extChoiceText[i], sizeof st.extChoiceText[i], "%s", sel >= 0 ? ExtensionsChoiceOption(i, sel) : "");
    }
    SelGetInfo(sel, doc, &st.info);
    return st;
}

bool ActionsEdit(RibbonAction act, const RibbonState *st, const EditTarget *t)
{
    switch (act.item) {
        case RB_UNDO:
        case RB_REDO:
            if (t->editor->active) TextEditorCommit(t->editor, t->doc);
            if ((act.item == RB_UNDO) ? HistoryUndo(t->history, t->doc) : HistoryRedo(t->history, t->doc))
                SelPrune(t->selection, t->doc);
            break;
        case RB_PASTE:      ClipboardPaste(t->clipboard, t->doc, t->selection); break;
        case RB_CUT:        if (ClipboardCopy(t->clipboard, t->selection, t->doc)) SelDelete(t->selection, t->doc); break;
        case RB_COPY:       ClipboardCopy(t->clipboard, t->selection, t->doc); break;
        case RB_DUPLICATE:  SelDuplicate(t->selection, t->doc); break;
        case RB_DELETE:     SelDelete(t->selection, t->doc); break;
        case RB_FONT_MINUS: SelSetFontSize(t->selection, t->doc, 0.0f, -1.0f); break;
        case RB_FONT_PLUS:  SelSetFontSize(t->selection, t->doc, 0.0f, +1.0f); break;
        case RB_FONT_FIELD: SelSetFontSize(t->selection, t->doc, act.value, 0.0f); break;
        case RB_FONT_ALL:   DocSetAllFontSize(t->doc, st->info.fontSize); break;
        case RB_WIDTH_FIELD:  SelSetSize(t->selection, t->doc, PageMmToUnits(act.value), 0.0f); break;
        case RB_HEIGHT_FIELD: SelSetSize(t->selection, t->doc, 0.0f, PageMmToUnits(act.value)); break;
        case RB_SAME_SIZE:    SelEqualizeSize(t->selection, t->doc); break;
        case RB_UL_SOLID:   SelToggleUnderline(t->selection, t->doc, UNDERLINE_SOLID);  break;
        case RB_UL_DASHED:  SelToggleUnderline(t->selection, t->doc, UNDERLINE_DASHED); break;
        case RB_DOUBLE:     SelToggleDoubleLine(t->selection, t->doc); break;
        case RB_ARROW:      SelToggleArrow(t->selection, t->doc); break;
        case RB_ORTHO:      SelToggleOrthogonal(t->selection, t->doc); break;
        case RB_CONN_RESET: SelResetConnections(t->selection, t->doc); break;
        case RB_PAGE_A5:
        case RB_PAGE_A4:
        case RB_PAGE_A3: {   // se puede deshacer; lo que quedaría fuera se mete en la hoja
            PageSize page = (act.item == RB_PAGE_A5) ? PAGE_A5 : (act.item == RB_PAGE_A4) ? PAGE_A4 : PAGE_A3;
            if (page != t->doc->page) DocSetPage(t->doc, page);
            break;
        }
        case RB_ALIGN_LEFT:   SelAlign(t->selection, t->doc, ALIGN_LEFT);   break;
        case RB_ALIGN_CENTER: SelAlign(t->selection, t->doc, ALIGN_CENTER); break;
        case RB_ALIGN_RIGHT:  SelAlign(t->selection, t->doc, ALIGN_RIGHT);  break;
        case RB_ALIGN_TOP:    SelAlign(t->selection, t->doc, ALIGN_TOP);    break;
        case RB_ALIGN_MIDDLE: SelAlign(t->selection, t->doc, ALIGN_MIDDLE); break;
        case RB_ALIGN_BOTTOM: SelAlign(t->selection, t->doc, ALIGN_BOTTOM); break;
        case RB_DISTRIBUTE_H: SelDistribute(t->selection, t->doc, true);    break;
        case RB_DISTRIBUTE_V: SelDistribute(t->selection, t->doc, false);   break;
        default: return false;
    }
    return true;
}

bool ActionsPreference(RibbonItem item)
{
    Settings *prefs = SettingsGet();
    switch (item) {
        case RB_CROP_EXPORT:  prefs->cropExport = !prefs->cropExport; break;
        case RB_GRID:         prefs->grid       = !prefs->grid;       break;
        case RB_MAGNET:       prefs->magnet     = !prefs->magnet;     break;
        case RB_SHRINK:       prefs->shrinkText = !prefs->shrinkText; break;
        case RB_ARROW_OPEN:   prefs->closedArrow = false; break;
        case RB_ARROW_CLOSED: prefs->closedArrow = true;  break;
        case RB_THEME_LIGHT:
        case RB_THEME_DARK:
            prefs->darkMode = (item == RB_THEME_DARK);
            ThemeSetDark(prefs->darkMode);
            break;
        case RB_UI_MINUS:
        case RB_UI_PLUS: {
            int step = AppWindowNextUiStep(item == RB_UI_MINUS ? -1 : +1);
            if (step != 0) prefs->uiScale = step;
            break;
        }
        case RB_UI_AUTO:   // de automático a fijo (el tamaño actual), o al revés
            prefs->uiScale = (prefs->uiScale == 0) ? (int)(UiScale() * 100.0f + 0.5f) : 0;
            break;
        case RB_EXT_0: case RB_EXT_1: case RB_EXT_2: case RB_EXT_3:
        case RB_EXT_4: case RB_EXT_5: case RB_EXT_6: case RB_EXT_7:
            ExtensionsToggleFlip(item - RB_EXT_0);
            break;
        case RB_EXTNUM_MINUS_0: case RB_EXTNUM_MINUS_1: case RB_EXTNUM_MINUS_2: case RB_EXTNUM_MINUS_3:
            ExtensionsNumberStep((item - RB_EXTNUM_MINUS_0) / 2, -1);
            break;
        case RB_EXTNUM_PLUS_0: case RB_EXTNUM_PLUS_1: case RB_EXTNUM_PLUS_2: case RB_EXTNUM_PLUS_3:
            ExtensionsNumberStep((item - RB_EXTNUM_PLUS_0) / 2, +1);
            break;
        default: return false;
    }
    return true;
}
