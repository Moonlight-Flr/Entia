// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include "statustext.h"
#include "notice.h"
#include "settings.h"

void StatusTextBuild(char *out, size_t size, Tool tool, const TextEditor *editor,
                     const ConnectTool *connectTool, const Placement *placement,
                     const Selection *selection, const Document *doc)
{
    if (NoticeVisible())
        snprintf(out, size, "%s", NoticeText());
    else if (editor->active)
        snprintf(out, size,
                 "Escribiendo  ·  Enter para terminar  ·  Mayús+Enter: nueva línea  ·  Doble clic: palabra  ·  Triple clic: todo  ·  Esc para cancelar");
    else if (ConnectToolIsArmed(connectTool))
        snprintf(out, size, "Conexión: %s  ·  %s  ·  Esc para %s",
                 ConnectToolKindName(connectTool),
                 ConnectToolHasSource(connectTool) ? "clic en el segundo símbolo" : "clic en el primer símbolo",
                 ConnectToolHasSource(connectTool) ? "soltar el primero" : "terminar");
    else if (PlacementIsActive(placement))
        snprintf(out, size, "Colocando: %s  ·  clic en la hoja (Esc para cancelar)", PlacementTypeName(placement));
    else if (selection->count == 1 && DocFindConnectionById(doc, selection->ids[0]) >= 0)
        snprintf(out, size,
                 "Conexión  ·  Doble clic o Enter: etiqueta  ·  Arrastra la línea para moverla, el rombo central para doblarla o los extremos  ·  Doble clic en un punto lo quita  ·  O: ortogonal  ·  R: restablecer");
    else if (selection->count == 1)
        snprintf(out, size, "1 elemento seleccionado  ·  Doble clic o Enter para escribir  ·  Flechas: mover (Mayús: más)  ·  Ctrl al redimensionar: desde el centro  ·  Supr para borrar");
    else if (selection->count > 1)
        snprintf(out, size, "%d elementos seleccionados  ·  Flechas: mover (Mayús: más)  ·  Ctrl+1: verlos de cerca  ·  Supr para borrar",
                 selection->count);
    else
        snprintf(out, size,
                 "Herramienta: %s  ·  Imán: %s (I)  ·  Rejilla: %s (G)  ·  Alt al arrastrar los anula  ·  Ctrl+Z deshacer  ·  Ctrl+Y rehacer",
                 (tool == TOOL_HAND) ? "Mano (H)" : "Cursor (C)",
                 SettingsGet()->magnet ? "sí" : "no", SettingsGet()->grid ? "sí" : "no");
}
