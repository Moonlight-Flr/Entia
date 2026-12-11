#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "theme.h"
#include "layout.h"
#include "ui.h"
#include "page.h"
#include "canvas.h"
#include "textinput.h"
#include "fonts.h"
#include "document.h"
#include "palette.h"
#include "placement.h"
#include "selection.h"
#include "selectiontool.h"
#include "texteditor.h"
#include "scroll.h"
#include "history.h"
#include "connecttool.h"
#include "ribbon.h"
#include "clipboard.h"
#include "settings.h"
#include "filestate.h"
#include "appwindow.h"
#include "export.h"
#include "recovery.h"
#include "help.h"
#include "platform.h"
#include "about.h"

#define NOTICE_SECONDS        5.0    // tiempo que se ve el aviso tras guardar o exportar
#define NOTICE_FADE           0.35   // segundos que tarda en aparecer y en desvanecerse
#define CONN_DOUBLE_CLICK_HIT 6.0f   // distancia para hacer doble clic sobre una línea (píxeles)
#define PANEL_EDGE_INSIDE     3.0f   // zona para arrastrar el borde del panel: un poco por dentro...
                                     // ...y todo el hueco hasta el lienzo (UI_GAP)

// Cambia el cursor del ratón solo cuando hace falta (no en cada fotograma)
static int currentCursor = MOUSE_CURSOR_DEFAULT;

static void SetCursorIfChanged(int cursor)
{
    if (cursor != currentCursor) {
        SetMouseCursor(cursor);
        currentCursor = cursor;
    }
}

// Lo que la barra de Inicio necesita saber para pintar sus botones
static RibbonState MakeRibbonState(const History *history, Tool tool, const Selection *sel,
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
    st.helpOpen     = helpOpen;
    SelGetInfo(sel, doc, &st.info);
    return st;
}

// Antes de guardar, abrir o cerrar: termina la escritura en curso y apunta el último cambio
// en el historial (así cuenta para saber si hay cambios sin guardar)
static void SettlePendingEdits(TextEditor *editor, Document *doc, History *history)
{
    if (editor->active) TextEditorCommit(editor, doc);
    HistoryTrack(history, doc);
}

// Tras abrir o crear un diagrama: historial nuevo, nada seleccionado ni a medias, hoja ajustada
static void StartFreshSession(History *history, const Document *doc, Selection *sel,
                              Placement *placement, ConnectTool *connectTool,
                              CanvasView *view, Rectangle canvas)
{
    HistoryFree(history);
    HistoryInit(history, doc);
    SelClear(sel);
    PlacementCancel(placement);
    ConnectToolCancel(connectTool);
    CanvasViewFit(view, canvas, PageGetSize(doc->page));
}

// Exportar: pregunta dónde (proponiendo el nombre del diagrama) y escribe el archivo.
// 'pngWidth' = 0 para PDF. Devuelve el mensaje para la barra de estado
static void ExportDiagram(const Document *doc, const FileState *file, int pngWidth,
                          char *notice, size_t noticeSize)
{
    const char *ext = (pngWidth > 0) ? "png" : "pdf";
    char suggested[PLATFORM_PATH_MAX], path[PLATFORM_PATH_MAX];
    FileStateSuggestPath(file, ext, suggested, sizeof suggested);

    bool chosen = (pngWidth > 0)
        ? PlatformSaveDialog("Exportar imagen PNG", "png", "Imagen PNG", suggested, path, sizeof path)
        : PlatformSaveDialog("Exportar a PDF", "pdf", "Documento PDF", suggested, path, sizeof path);
    if (!chosen) return;

    bool ok = (pngWidth > 0) ? ExportPng(doc, path, pngWidth) : ExportPdf(doc, path);
    if (!ok) {
        char message[PLATFORM_PATH_MAX + 200];
        snprintf(message, sizeof message,
                 "No se ha podido exportar:\n%s\n\nComprueba que la carpeta existe y que el archivo "
                 "no está abierto en otro programa.", path);
        PlatformShowError(message);
        return;
    }
    const char *name = path;
    for (const char *p = path; *p; p++) if (*p == '/' || *p == '\\') name = p + 1;
    snprintf(notice, noticeSize, "Exportado: %.250s", name);   // nombres muy largos se cortan
}

// Título de la ventana: "Entia - Nombre" (con * si hay cambios sin guardar).
// Solo se cambia cuando hace falta
static void UpdateWindowTitle(const char *name, bool dirty)
{
    static char current[320] = "";
    char title[320];
    snprintf(title, sizeof title, "Entia - %s%s", name, dirty ? "*" : "");
    if (strcmp(title, current) != 0) {
        SetWindowTitle(title);
        snprintf(current, sizeof current, "%s", title);
    }
}

// Abre la ventana de atajos (otra copia de Entia) o la cierra si ya está abierta
static void ToggleHelpWindow(PlatformProcess *help)
{
    if (PlatformProcessRunning(help)) {
        PlatformProcessKill(help);
        return;
    }
    char info[32];   // "<este proceso>,<pantalla donde está Entia>"
    snprintf(info, sizeof info, "%u,%d", PlatformProcessId(), GetCurrentMonitor());
    if (!PlatformSpawnSelf(HELP_WINDOW_ARG, info, help))
        PlatformShowError("No se pudo abrir la ventana de atajos.");
}

// ¿Está el ratón sobre el borde derecho del panel de símbolos (para cambiar su ancho)?
static bool OverPanelEdge(Rectangle panel, Vector2 mouse)
{
    float edge = panel.x + panel.width;
    return mouse.x >= edge - PANEL_EDGE_INSIDE && mouse.x < edge + UI_GAP &&
           mouse.y >= panel.y && mouse.y <= panel.y + panel.height;
}

int main(int argc, char **argv)
{
    // ¿Es la copia que muestra la ventana de atajos? (Entia se lanza así a sí mismo con F1)
    if (argc >= 3 && strcmp(argv[1], HELP_WINDOW_ARG) == 0) {
        unsigned parent  = 0;
        int      monitor = -1;
        sscanf(argv[2], "%u,%d", &parent, &monitor);
        return HelpWindowRun(parent, monitor);
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Entia - Sin título");
    SetWindowMinSize(1060, 560);   // lo justo para que quepan todos los botones de Inicio
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc no cierra la app
    FontsLoad();
    ScrollInit();
    SettingsLoad();   // preferencias guardadas (entia.cfg): imán, rejilla, modo oscuro...

    Settings  *prefs     = SettingsGet();
    int        activeTab = 1;            // 0 = Archivo, 1 = Inicio, 2 = Opciones, 3 = Ayuda
    Tool       tool      = TOOL_SELECT;
    CanvasView view      = { 0 };

    Document doc;
    DocInit(&doc, PAGE_A4);

    History history;
    HistoryInit(&history, &doc);

    Placement placement;
    PlacementInit(&placement);

    Selection     selection;
    SelectionTool selectTool;
    SelInit(&selection);
    SelectionToolInit(&selectTool);

    TextEditor editor;
    TextEditorInit(&editor);

    ConnectTool connectTool;
    ConnectToolInit(&connectTool);

    Ribbon ribbon;
    RibbonInit(&ribbon);

    Clipboard clipboard;
    ClipboardInit(&clipboard);

    // Para detectar el doble clic sobre un símbolo o una conexión
    double lastClickTime = -1.0;
    int    lastClickId   = -1;

    // Campo para escribir el porcentaje de zoom (máx. 3 cifras, solo números)
    TextInput zoomInput = { 0 };
    zoomInput.maxLength  = 3;
    zoomInput.digitsOnly = true;

    // Archivo del diagrama (aún sin guardar)
    FileState file;
    FileStateReset(&file, &history);

    // Recuperación automática: copia tras cada cambio sin guardar. Si la vez anterior Entia
    // se cerró de golpe, se ofrece recuperar lo que no se guardó
    Recovery recovery;
    RecoveryInit(&recovery);
    {
        char origin[PLATFORM_PATH_MAX];
        if (RecoveryOffer(&recovery, &doc, origin, sizeof origin)) {
            HistoryFree(&history);
            HistoryInit(&history, &doc);
            snprintf(file.path, sizeof file.path, "%s", origin);
            file.savedState = -1;   // lo recuperado cuenta como "sin guardar"
        }
    }

    // Ventana de atajos (F1: otra copia de Entia, ver help.h) y ventana "Acerca de"
    PlatformProcess helpWindow = { 0 };
    bool      showAbout = false;
    Texture2D aboutBackground = { 0 };

    // Arrastre del borde del panel de símbolos
    bool   resizingPanel  = false;
    float  panelGrabDelta = 0.0f;   // distancia entre el ratón y el borde al empezar
    double lastEdgeClick  = -1.0;   // doble clic en el borde: ancho por defecto

    // Aviso temporal en la barra de estado (por ejemplo, "Exportado: ...")
    char   notice[300] = "";
    double noticeUntil = 0.0;

    // Al arrancar, la hoja entera se ajusta al espacio disponible
    Layout L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), prefs->panelWidth);
    CanvasViewFit(&view, L.canvas, PageGetSize(doc.page));
    PageSize shownPage = doc.page;   // si la hoja cambia (Opciones, deshacer...), se reajusta la vista

    for (;;)
    {
        // Cerrar la ventana (X): si hay cambios, se pregunta antes. "Cancelar" sigue en la app
        if (WindowShouldClose()) {
            SettlePendingEdits(&editor, &doc, &history);
            if (FileStateConfirmDiscard(&file, &doc, &history)) break;
            AppCancelClose();
        }

        ThemeUpdate(GetFrameTime());   // transición entre modo claro y oscuro

        // ===== 1) Calcular zonas =====
        L = LayoutCompute(GetScreenWidth(), GetScreenHeight(), prefs->panelWidth);
        Vector2      pageSize = PageGetSize(doc.page);
        Vector2      mouse    = GetMousePosition();
        bool         ctrl     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        ZoomControls zc       = UiStatusZoomControls(L.statusBar);

        Vector2      world    = GetScreenToWorld2D(mouse, CanvasViewCamera(&view, L.canvas));
        bool         overCanvas = CheckCollisionPointRec(mouse, L.canvas);

        // F1: abrir o cerrar la ventana de atajos
        if (IsKeyPressed(KEY_F1)) ToggleHelpWindow(&helpWindow);

        // ¿Se está escribiendo en algún campo? Entonces los atajos de una letra no actúan
        bool typing = zoomInput.active || editor.active || RibbonIsTyping(&ribbon);

        // ===== 2) Entrada =====
        // Escritura del porcentaje de zoom
        if (zoomInput.active && TextInputUpdate(&zoomInput) == TEXTINPUT_CONFIRMED && zoomInput.length > 0)
            CanvasViewSetZoom(&view, L.canvas, (float)atoi(zoomInput.buffer) / 100.0f);

        // Escritura del texto de un símbolo
        if (editor.active) TextEditorUpdate(&editor, &doc);

        // Enter o F2 con un símbolo o una conexión seleccionados: empezar a escribir
        if (!typing && selection.count == 1 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_F2)))
            TextEditorBegin(&editor, &doc, selection.ids[0]);

        // Atajos de herramienta (cambiar de herramienta cancela la colocación o conexión en curso)
        if (!typing && !ctrl && (IsKeyPressed(KEY_H) || IsKeyPressed(KEY_C))) {
            tool = IsKeyPressed(KEY_H) ? TOOL_HAND : TOOL_SELECT;
            PlacementCancel(&placement);
            ConnectToolCancel(&connectTool);
        }

        // Esc: cancela, por orden, la colocación, la conexión en curso o la selección
        if (!typing && IsKeyPressed(KEY_ESCAPE)) {
            if (PlacementIsActive(&placement))       PlacementCancel(&placement);
            else if (ConnectToolIsArmed(&connectTool)) ConnectToolEscape(&connectTool);
            else                                     SelClear(&selection);
        }

        // Ctrl+Z: deshacer  ·  Ctrl+Y o Ctrl+Mayús+Z: rehacer (manteniendo pulsado se repite)
        if (!typing && ctrl) {
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            bool keyZ  = IsKeyPressed(KEY_Z) || IsKeyPressedRepeat(KEY_Z);
            bool keyY  = IsKeyPressed(KEY_Y) || IsKeyPressedRepeat(KEY_Y);
            bool done  = false;
            if (keyZ && !shift)        done = HistoryUndo(&history, &doc);
            else if (keyY || keyZ)     done = HistoryRedo(&history, &doc);
            if (done) SelPrune(&selection, &doc);   // quitar de la selección lo que ya no existe
        }

        // O: modo ortogonal (solo tramos horizontales y verticales) en las conexiones seleccionadas
        if (!typing && !ctrl && IsKeyPressed(KEY_O)) SelToggleOrthogonal(&selection, &doc);

        // I: activar o desactivar el imán (guías de alineación y ángulos rectos)
        if (!typing && !ctrl && IsKeyPressed(KEY_I)) SettingsGet()->magnet = !SettingsGet()->magnet;

        // G: mostrar u ocultar la rejilla (con ella, los centros se ajustan a sus puntos)
        if (!typing && !ctrl && IsKeyPressed(KEY_G)) SettingsGet()->grid = !SettingsGet()->grid;

        // Ctrl+C copiar · Ctrl+X cortar · Ctrl+V pegar · Ctrl+D duplicar
        // (mientras se escribe, Ctrl+C/X/V son del texto: los gestiona el editor)
        if (!typing && ctrl && IsKeyPressed(KEY_C)) ClipboardCopy(&clipboard, &selection, &doc);
        if (!typing && ctrl && IsKeyPressed(KEY_X) && ClipboardCopy(&clipboard, &selection, &doc))
            SelDelete(&selection, &doc);
        if (!typing && ctrl && (IsKeyPressed(KEY_V) || IsKeyPressedRepeat(KEY_V)))
            ClipboardPaste(&clipboard, &doc, &selection);
        if (!typing && ctrl && IsKeyPressed(KEY_D)) SelDuplicate(&selection, &doc);

        // Supr: borrar los seleccionados  ·  Ctrl+A: seleccionar todo
        if (!typing && IsKeyPressed(KEY_DELETE)) SelDelete(&selection, &doc);
        if (!typing && ctrl && IsKeyPressed(KEY_A)) SelSelectAll(&selection, &doc);

        // Archivo: Ctrl+N nuevo · Ctrl+O abrir · Ctrl+S guardar · Ctrl+Mayús+S guardar como.
        // (Funcionan también mientras se escribe en un símbolo: el texto se termina antes)
        RibbonItem fileAction = RB_NONE;
        if (ctrl && !zoomInput.active && !RibbonIsTyping(&ribbon)) {
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (IsKeyPressed(KEY_N)) fileAction = RB_NEW;
            if (IsKeyPressed(KEY_O)) fileAction = RB_OPEN;
            if (IsKeyPressed(KEY_S)) fileAction = shift ? RB_SAVE_AS : RB_SAVE;
            if (IsKeyPressed(KEY_E)) fileAction = RB_EXPORT_PDF;
        }

        // Pestañas del menú (Archivo / Inicio / Opciones / Ayuda)
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int tab = UiMenuTabAt(L.menuBar, mouse);
            if (tab >= 0) activeTab = tab;
        }

        // Borde derecho del panel de símbolos: arrastrarlo cambia su ancho (doble clic: el de siempre)
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && OverPanelEdge(L.leftPanel, mouse)) {
            if (GetTime() - lastEdgeClick < 0.4) {
                prefs->panelWidth = UI_PANEL_W;
                lastEdgeClick = -1.0;
            } else {
                resizingPanel  = true;
                panelGrabDelta = mouse.x - (L.leftPanel.x + L.leftPanel.width);
                lastEdgeClick  = GetTime();
            }
        }
        if (resizingPanel) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                int w = (int)(mouse.x - panelGrabDelta - L.leftPanel.x + 0.5f);
                prefs->panelWidth = (w < UI_PANEL_MIN_W) ? UI_PANEL_MIN_W : (w > UI_PANEL_MAX_W) ? UI_PANEL_MAX_W : w;
            } else {
                resizingPanel = false;
            }
        }
        if (prefs->panelWidth != (int)L.leftPanel.width) {   // las zonas cambian en este mismo fotograma
            L          = LayoutCompute(GetScreenWidth(), GetScreenHeight(), prefs->panelWidth);
            overCanvas = CheckCollisionPointRec(mouse, L.canvas);
            world      = GetScreenToWorld2D(mouse, CanvasViewCamera(&view, L.canvas));
        }

        // Botones de la pestaña activa
        RibbonState ribbonState = MakeRibbonState(&history, tool, &selection, &doc, &clipboard, PlatformProcessRunning(&helpWindow));

        {
            RibbonAction act = RibbonUpdate(&ribbon, L.ribbon, activeTab, &ribbonState);
            if (act.item >= RB_NEW && act.item <= RB_PNG_2K) fileAction = act.item;
            switch (act.item) {
                case RB_UNDO:
                case RB_REDO:
                    if (editor.active) TextEditorCommit(&editor, &doc);
                    if ((act.item == RB_UNDO) ? HistoryUndo(&history, &doc) : HistoryRedo(&history, &doc))
                        SelPrune(&selection, &doc);
                    break;
                case RB_SELECT:
                case RB_HAND:
                    tool = (act.item == RB_HAND) ? TOOL_HAND : TOOL_SELECT;
                    PlacementCancel(&placement);
                    ConnectToolCancel(&connectTool);
                    break;
                case RB_PASTE:      ClipboardPaste(&clipboard, &doc, &selection); break;
                case RB_CUT:        if (ClipboardCopy(&clipboard, &selection, &doc)) SelDelete(&selection, &doc); break;
                case RB_COPY:       ClipboardCopy(&clipboard, &selection, &doc); break;
                case RB_DUPLICATE:  SelDuplicate(&selection, &doc); break;
                case RB_DELETE:     SelDelete(&selection, &doc); break;
                case RB_FONT_MINUS: SelSetFontSize(&selection, &doc, 0.0f, -1.0f); break;
                case RB_FONT_PLUS:  SelSetFontSize(&selection, &doc, 0.0f, +1.0f); break;
                case RB_FONT_FIELD: SelSetFontSize(&selection, &doc, act.value, 0.0f); break;
                case RB_FONT_ALL:   DocSetAllFontSize(&doc, ribbonState.info.fontSize); break;
                case RB_WIDTH_FIELD:  SelSetSize(&selection, &doc, PageMmToUnits(act.value), 0.0f); break;
                case RB_HEIGHT_FIELD: SelSetSize(&selection, &doc, 0.0f, PageMmToUnits(act.value)); break;
                case RB_SAME_SIZE:    SelEqualizeSize(&selection, &doc); break;
                case RB_UL_SOLID:   SelToggleUnderline(&selection, &doc, UNDERLINE_SOLID);  break;
                case RB_UL_DASHED:  SelToggleUnderline(&selection, &doc, UNDERLINE_DASHED); break;
                case RB_DOUBLE:     SelToggleDoubleLine(&selection, &doc); break;
                case RB_ARROW:      SelToggleArrow(&selection, &doc); break;
                case RB_ORTHO:      SelToggleOrthogonal(&selection, &doc); break;
                case RB_GRID:       SettingsGet()->grid       = !SettingsGet()->grid;       break;
                case RB_MAGNET:     SettingsGet()->magnet     = !SettingsGet()->magnet;     break;
                case RB_SHRINK:     SettingsGet()->shrinkText = !SettingsGet()->shrinkText; break;
                case RB_PAGE_A5:
                case RB_PAGE_A4:
                case RB_PAGE_A3: {   // se puede deshacer; lo que quedaría fuera se mete en la hoja
                    PageSize page = (act.item == RB_PAGE_A5) ? PAGE_A5 : (act.item == RB_PAGE_A4) ? PAGE_A4 : PAGE_A3;
                    if (page != doc.page) DocSetPage(&doc, page);
                    break;
                }
                case RB_ARROW_OPEN:   prefs->closedArrow = false; break;
                case RB_ARROW_CLOSED: prefs->closedArrow = true;  break;
                case RB_THEME_LIGHT:
                case RB_THEME_DARK:
                    prefs->darkMode = (act.item == RB_THEME_DARK);
                    ThemeSetDark(prefs->darkMode);
                    break;
                case RB_SHORTCUTS: ToggleHelpWindow(&helpWindow); break;
                case RB_ABOUT:     showAbout = true;       break;
                default: break;
            }
        }

        // Acciones de archivo (de la pestaña Archivo o de los atajos)
        if (fileAction != RB_NONE) {
            SettlePendingEdits(&editor, &doc, &history);
            switch (fileAction) {
                case RB_SAVE:
                case RB_SAVE_AS:
                    if (FileStateSave(&file, &doc, &history, fileAction == RB_SAVE_AS)) {
                        char name[256];
                        FileStateName(&file, name, sizeof name);
                        snprintf(notice, sizeof notice, "Guardado: %.250s.entia", name);
                        noticeUntil = GetTime() + NOTICE_SECONDS;
                    }
                    break;
                case RB_EXPORT_PDF:
                case RB_PNG_HD:
                case RB_PNG_FULLHD:
                case RB_PNG_2K: {
                    int width = (fileAction == RB_PNG_HD)     ? EXPORT_PNG_HD
                              : (fileAction == RB_PNG_FULLHD) ? EXPORT_PNG_FULLHD
                              : (fileAction == RB_PNG_2K)     ? EXPORT_PNG_2K : 0;
                    notice[0] = '\0';
                    ExportDiagram(&doc, &file, width, notice, sizeof notice);
                    if (notice[0] != '\0') noticeUntil = GetTime() + NOTICE_SECONDS;
                    break;
                }
                case RB_NEW:
                    if (FileStateConfirmDiscard(&file, &doc, &history)) {
                        DocFree(&doc);
                        DocInit(&doc, PAGE_A4);
                        StartFreshSession(&history, &doc, &selection, &placement, &connectTool, &view, L.canvas);
                        FileStateReset(&file, &history);
                    }
                    break;
                case RB_OPEN:
                    if (FileStateConfirmDiscard(&file, &doc, &history) && FileStateOpen(&file, &doc)) {
                        StartFreshSession(&history, &doc, &selection, &placement, &connectTool, &view, L.canvas);
                        FileStateOpened(&file, &history);
                    }
                    break;
                default: break;
            }
            pageSize = PageGetSize(doc.page);
        }

        // La hoja ha cambiado de tamaño (Opciones, deshacer, abrir...): se ve entera otra vez
        if (doc.page != shownPage) {
            shownPage = doc.page;
            pageSize  = PageGetSize(doc.page);
            CanvasViewFit(&view, L.canvas, pageSize);
        }

        // Ctrl+0: ajustar la hoja a la ventana
        if (ctrl && (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)))
            CanvasViewFit(&view, L.canvas, pageSize);

        // Clics en el control de zoom de la barra inferior
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            // Clic fuera del porcentaje mientras se escribe: se cancela la edición
            if (zoomInput.active && !CheckCollisionPointRec(mouse, zc.label))
                TextInputCancel(&zoomInput);

            if      (CheckCollisionPointRec(mouse, zc.fit))   CanvasViewFit(&view, L.canvas, pageSize);
            else if (CheckCollisionPointRec(mouse, zc.minus)) CanvasViewZoomStep(&view, L.canvas, -1);
            else if (CheckCollisionPointRec(mouse, zc.plus))  CanvasViewZoomStep(&view, L.canvas, +1);
            else if (CheckCollisionPointRec(mouse, zc.label) && !zoomInput.active) {
                char current[8];
                snprintf(current, sizeof current, "%d", CanvasViewZoomPercent(&view));
                TextInputBegin(&zoomInput, current);
            }
        }

        // Clics relacionados con la edición de texto:
        //  - mientras se escribe: clic dentro del símbolo coloca el cursor de texto;
        //    clic fuera termina la edición (conservando el texto)
        //  - doble clic sobre un símbolo: empezar a escribir en él
        //  - doble clic sobre una conexión o su etiqueta: escribir la etiqueta
        bool clickConsumed = false;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (editor.active) {
                if (overCanvas && TextEditorIsOverShape(&editor, &doc, world)) {
                    TextEditorClickAt(&editor, &doc, world);   // clic dentro: mover el cursor ahí
                    clickConsumed = true;
                } else {
                    TextEditorCommit(&editor, &doc);           // clic fuera: terminar
                }
            } else if (overCanvas && tool == TOOL_SELECT && !PlacementIsActive(&placement) &&
                       !ConnectToolIsArmed(&connectTool)) {
                // (sobre un punto de la selección, el clic es para la herramienta)
                // Lo que hay bajo el ratón: etiqueta (está encima), símbolo o línea de una conexión
                int id = -1;
                if (!SelectionToolOverHandle(&selection, &doc, L.canvas, &view)) {
                    int label = DocHitTestLabel(&doc, world);
                    int index = (label < 0) ? DocHitTest(&doc, world) : -1;
                    int conn  = (label < 0 && index < 0)
                              ? DocHitTestConnection(&doc, world, CONN_DOUBLE_CLICK_HIT / view.zoom) : -1;
                    if (label >= 0)      id = doc.conns[label].id;
                    else if (index >= 0) id = doc.shapes[index].id;
                    else if (conn >= 0)  id = doc.conns[conn].id;
                }
                if (id >= 0 && id == lastClickId && GetTime() - lastClickTime < 0.4) {
                    SelSetSingle(&selection, id);
                    clickConsumed = TextEditorBegin(&editor, &doc, id);
                    lastClickId   = -1;
                } else {
                    lastClickId   = id;
                    lastClickTime = GetTime();
                }
            }
        }

        // Seleccionar texto arrastrando el ratón (tras pulsar dentro del texto que se edita)
        if (editor.active) TextEditorMouseUpdate(&editor, &doc, world);

        // Panel: desplazamiento con la rueda si no cabe todo
        PaletteUpdate(L.leftPanel);

        // Colocar símbolos desde el panel (al elegir uno se vuelve a la herramienta cursor).
        // El símbolo recién colocado queda seleccionado
        bool wasPlacing = PlacementIsActive(&placement);
        bool placed = PlacementUpdate(&placement, L.leftPanel, L.canvas, &view, &doc);
        if (placed) SelSetSingle(&selection, doc.shapes[doc.count - 1].id);

        // Crear conexiones (el tipo elegido en el panel sigue activo hasta pulsar Esc o C).
        // La conexión recién creada queda seleccionada
        bool wasConnecting = ConnectToolIsArmed(&connectTool);
        int  connected = ConnectToolUpdate(&connectTool, L.leftPanel, L.canvas, &view, &doc);
        if (connected >= 0) SelSetSingle(&selection, connected);

        // Elegir una figura cancela la conexión, y al revés
        if (!wasConnecting && ConnectToolIsArmed(&connectTool)) PlacementCancel(&placement);
        if (!wasPlacing && PlacementIsActive(&placement))       ConnectToolCancel(&connectTool);
        if (PlacementIsActive(&placement) || ConnectToolIsArmed(&connectTool)) tool = TOOL_SELECT;

        // Seleccionar y mover (solo con el cursor, sin colocar, conectar ni escribir)
        if (!placed && !clickConsumed && !editor.active && !PlacementIsActive(&placement) &&
            !ConnectToolIsArmed(&connectTool) && tool == TOOL_SELECT)
            SelectionToolUpdate(&selectTool, &selection, &doc, L.canvas, &view);

        // Lienzo: rueda, touchpad y arrastre
        CanvasViewUpdate(&view, L.canvas, pageSize, tool);

        // Historial: cuando no hay nada a medias (ratón suelto, sin escribir), se guarda
        // el estado si ha cambiado. Así un arrastre o una edición de texto cuentan como un solo paso
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !editor.active)
            HistoryTrack(&history, &doc);

        // Preferencias: se guardan en entia.cfg en cuanto cambian (al soltar el ratón, no a cada paso)
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && SettingsChanged()) SettingsSave();

        // Copia de recuperación tras cada cambio (o se borra si ya está todo guardado)
        RecoveryUpdate(&recovery, &doc, &history, &file);

        // Cursor del ratón según lo que se esté haciendo
        int cursor = MOUSE_CURSOR_DEFAULT;
        if (resizingPanel || (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && OverPanelEdge(L.leftPanel, mouse)))
            cursor = MOUSE_CURSOR_RESIZE_EW;
        else if (view.panning || (tool == TOOL_HAND && overCanvas))  cursor = MOUSE_CURSOR_RESIZE_ALL;
        else if (PlacementIsActive(&placement) && overCanvas)  cursor = MOUSE_CURSOR_CROSSHAIR;
        else if (ConnectToolIsArmed(&connectTool) && overCanvas) cursor = MOUSE_CURSOR_CROSSHAIR;
        else if (editor.active && overCanvas && TextEditorIsOverShape(&editor, &doc, world))
            cursor = MOUSE_CURSOR_IBEAM;
        else if (tool == TOOL_SELECT) {
            int c = SelectionToolCursor(&selectTool, &selection, &doc, L.canvas, &view);
            if (c >= 0) cursor = c;
        }
        SetCursorIfChanged(cursor);

        // Texto de la barra de estado
        char status[320];
        if (GetTime() < noticeUntil)
            snprintf(status, sizeof status, "%s", notice);
        else if (editor.active)
            snprintf(status, sizeof status,
                     "Escribiendo  ·  Enter para terminar  ·  Mayús+Enter: nueva línea  ·  Doble clic: palabra  ·  Triple clic: todo  ·  Esc para cancelar");
        else if (ConnectToolIsArmed(&connectTool))
            snprintf(status, sizeof status, "Conexión: %s  ·  %s  ·  Esc para %s",
                     ConnectToolKindName(&connectTool),
                     ConnectToolHasSource(&connectTool) ? "clic en el segundo símbolo"
                                                        : "clic en el primer símbolo",
                     ConnectToolHasSource(&connectTool) ? "soltar el primero" : "terminar");
        else if (PlacementIsActive(&placement))
            snprintf(status, sizeof status, "Colocando: %s  ·  clic en la hoja (Esc para cancelar)",
                     PlacementTypeName(&placement));
        else if (selection.count == 1 && DocFindConnectionById(&doc, selection.ids[0]) >= 0)
            snprintf(status, sizeof status,
                     "Conexión  ·  Doble clic o Enter: etiqueta  ·  Arrastra la línea para moverla, el rombo central para doblarla o los extremos  ·  Doble clic en un punto lo quita  ·  O: ortogonal");
        else if (selection.count == 1)
            snprintf(status, sizeof status, "1 elemento seleccionado  ·  Doble clic o Enter para escribir  ·  Ctrl al redimensionar: desde el centro  ·  Supr para borrar");
        else if (selection.count > 1)
            snprintf(status, sizeof status, "%d elementos seleccionados  ·  Supr para borrar",
                     selection.count);
        else
            snprintf(status, sizeof status,
                     "Herramienta: %s  ·  Imán: %s (I)  ·  Rejilla: %s (G)  ·  Alt al arrastrar los anula  ·  Ctrl+Z deshacer  ·  Ctrl+Y rehacer",
                     (tool == TOOL_HAND) ? "Mano (H)" : "Cursor (C)",
                     SettingsGet()->magnet ? "sí" : "no", SettingsGet()->grid ? "sí" : "no");

        // La barra se dibuja con el estado ya actualizado (tras deshacer, borrar...)
        ribbonState = MakeRibbonState(&history, tool, &selection, &doc, &clipboard, PlatformProcessRunning(&helpWindow));

        // Nombre del diagrama: en el título de la ventana y en su pestaña (rojo con * si hay
        // cambios sin guardar, verde si está guardado)
        char docName[256];
        FileStateName(&file, docName, sizeof docName);
        bool dirty = FileStateIsDirty(&file, &history);
        UpdateWindowTitle(docName, dirty);

        // ===== 3) Dibujar =====
        BeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            UiDrawTopBar(L.menuBar, L.ribbon, activeTab);
            RibbonDraw(&ribbon, &ribbonState);
            UiDrawLeftPanel(L.leftPanel);
            PaletteDraw(L.leftPanel, ConnectToolIsArmed(&connectTool)
                                     ? ConnectToolHighlightIndex(&connectTool)
                                     : PlacementHighlightIndex(&placement));
            UiDrawDocArea(L.docTabs, L.canvas, docName, !dirty);
            CanvasDraw(&view, L.canvas, &doc);
            SelectionToolDraw(&selectTool, &selection, &doc, L.canvas, &view);
            TextEditorDraw(&editor, &doc, L.canvas, &view);
            ConnectToolDraw(&connectTool, L.canvas, &view, &doc);
            UiDrawStatusBar(L.statusBar, CanvasViewZoomPercent(&view), status, &zoomInput);
            PlacementDrawPreview(&placement, L.canvas, &view, &doc);   // encima de todo
            // Aviso de "Guardado" o "Exportado": aparece y se desvanece suavemente
            double left = noticeUntil - GetTime(), shown = NOTICE_SECONDS - left;
            if (left > 0.0) {
                double fadeIn  = (shown < NOTICE_FADE) ? shown / NOTICE_FADE : 1.0;
                double fadeOut = (left  < NOTICE_FADE) ? left  / NOTICE_FADE : 1.0;
                UiDrawToast(L.canvas, notice, (float)((fadeIn < fadeOut) ? fadeIn : fadeOut));
            }

            RibbonDrawTooltip(&ribbon);   // encima de todo

            ScrollEndFrame();   // los movimientos de rueda de este fotograma ya se han usado
            if (showAbout) aboutBackground = AboutCaptureBackground();   // el fotograma, para verlo detrás
        EndDrawing();

        // Acerca de: ventana modal con su propio bucle (vuelve al cerrarla)
        if (showAbout) {
            showAbout = false;
            AboutRun(aboutBackground);
            currentCursor = MOUSE_CURSOR_DEFAULT;   // AboutRun lo deja así
        }
    }

    if (SettingsChanged()) SettingsSave();
    PlatformProcessKill(&helpWindow);   // la ventana de atajos se cierra con Entia
    RecoveryShutdown(&recovery);   // cierre normal: la copia ya no hace falta
    ClipboardFree(&clipboard);
    HistoryFree(&history);
    SelFree(&selection);
    DocFree(&doc);
    FontsUnload();
    CloseWindow();
    return 0;
}
