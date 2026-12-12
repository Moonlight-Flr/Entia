// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include "shortcuts.h"
#include "settings.h"
#include "page.h"

static bool CtrlDown(void)  { return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL); }
static bool ShiftDown(void) { return IsKeyDown(KEY_LEFT_SHIFT)   || IsKeyDown(KEY_RIGHT_SHIFT); }

// Pulsada ahora, o mantenida (se repite)
static bool PressedOrRepeat(int key) { return IsKeyPressed(key) || IsKeyPressedRepeat(key); }

void ShortcutsEdit(const EditTarget *t, bool *nudging)
{
    Document  *doc = t->doc;
    Selection *sel = t->selection;
    bool       ctrl = CtrlDown(), shift = ShiftDown();
    *nudging = false;

    if (ctrl) {
        // Ctrl+Z: deshacer  ·  Ctrl+Y o Ctrl+Mayús+Z: rehacer (manteniendo pulsado se repite)
        bool keyZ = PressedOrRepeat(KEY_Z), keyY = PressedOrRepeat(KEY_Y), done = false;
        if (keyZ && !shift)    done = HistoryUndo(t->history, doc);
        else if (keyY || keyZ) done = HistoryRedo(t->history, doc);
        if (done) SelPrune(sel, doc);   // quitar de la selección lo que ya no existe

        // Ctrl+C copiar · Ctrl+X cortar · Ctrl+V pegar · Ctrl+D duplicar · Ctrl+A seleccionar todo
        // (Ctrl+Mayús+C es "copiar como imagen": ver ShortcutsFile)
        if (!shift && IsKeyPressed(KEY_C)) ClipboardCopy(t->clipboard, sel, doc);
        if (IsKeyPressed(KEY_X) && ClipboardCopy(t->clipboard, sel, doc)) SelDelete(sel, doc);
        if (PressedOrRepeat(KEY_V)) ClipboardPaste(t->clipboard, doc, sel);
        if (IsKeyPressed(KEY_D)) SelDuplicate(sel, doc);
        if (IsKeyPressed(KEY_A)) SelSelectAll(sel, doc);
    } else {
        // Flechas: mover lo seleccionado 1 mm (con Mayús, 5 mm). Manteniendo pulsado se repite
        if (sel->count > 0) {
            float   step = PageMmToUnits(shift ? 5.0f : 1.0f);
            Vector2 move = { 0, 0 };
            if (PressedOrRepeat(KEY_LEFT))  move.x -= step;
            if (PressedOrRepeat(KEY_RIGHT)) move.x += step;
            if (PressedOrRepeat(KEY_UP))    move.y -= step;
            if (PressedOrRepeat(KEY_DOWN))  move.y += step;
            if (move.x != 0.0f || move.y != 0.0f) SelNudge(sel, doc, move);
            *nudging = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN);
        }
        // R: restablecer las conexiones seleccionadas · O: modo ortogonal (solo tramos
        // horizontales y verticales) · I: imán · G: rejilla
        if (IsKeyPressed(KEY_R)) SelResetConnections(sel, doc);
        if (IsKeyPressed(KEY_O)) SelToggleOrthogonal(sel, doc);
        if (IsKeyPressed(KEY_I)) SettingsGet()->magnet = !SettingsGet()->magnet;
        if (IsKeyPressed(KEY_G)) SettingsGet()->grid   = !SettingsGet()->grid;
    }

    // Supr: borrar los seleccionados
    if (IsKeyPressed(KEY_DELETE)) SelDelete(sel, doc);
}

RibbonItem ShortcutsFile(bool typingInShape)
{
    if (!CtrlDown()) return RB_NONE;
    bool       shift  = ShiftDown();
    RibbonItem action = RB_NONE;
    if (IsKeyPressed(KEY_N)) action = RB_NEW;
    if (IsKeyPressed(KEY_O)) action = RB_OPEN;
    if (IsKeyPressed(KEY_S)) action = shift ? RB_SAVE_AS : RB_SAVE;
    if (IsKeyPressed(KEY_E)) action = RB_EXPORT_PDF;
    if (shift && IsKeyPressed(KEY_C) && !typingInShape) action = RB_COPY_IMAGE;
    return action;
}
