// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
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
#include "recovery.h"
#include "help.h"
#include "platform.h"
#include "about.h"
#include "doctabs.h"
#include "docfile.h"
#include "tabstrip.h"
#include "extensions.h"
#include "recent.h"
#include "recentmenu.h"
#include "choicemenu.h"
#include "idle.h"
#include "notice.h"
#include "opener.h"
#include "fileactions.h"
#include "actions.h"
#include "shortcuts.h"
#include "statustext.h"
#include "uiscale.h"

#define ACTIVE_LINGER         0.8    // tras tocar algo, se sigue dibujando a ritmo normal este
                                     // tiempo (para las ayudas que salen al dejar el ratón quieto)
#define IDLE_WAIT             1.0    // en reposo, una vuelta cada segundo como mucho...
#define IDLE_WAIT_EXTENSIONS  0.25   // ...o más a menudo si hay extensiones (llevan su reloj)
#define CONN_DOUBLE_CLICK_HIT 6.0f   // distancia para hacer doble clic sobre una línea (píxeles)
#define PANEL_EDGE_INSIDE     3.0f   // zona para arrastrar el borde del panel: un poco por dentro...
                                     // ...y todo el hueco hasta el lienzo (UI_GAP)

// Antes de guardar, abrir o cerrar: termina la escritura en curso y apunta el último cambio
// en el historial (así cuenta para saber si hay cambios sin guardar)
// Opción elegida en el desplegable de una extensión: ¿la acepta? (puede abrir una ventana)
static bool AcceptExtensionChoice(int option, void *user)
{
    return ExtensionsChoiceTry(*(const int *)user, option);
}

static void SettlePendingEdits(TextEditor *editor, Document *doc, History *history)
{
    if (editor->active) TextEditorCommit(editor, doc);
    HistoryTrack(history, doc);
}

// Al arrancar, cada diagrama recuperado se abre en su pestaña (la primera aprovecha la
// "Sin título" vacía del principio)
typedef struct { DocTabs *tabs; Recovery *recovery; } RecoveredTarget;

static bool OpenRecoveredTab(const char *copyPath, const char *origin, void *user)
{
    RecoveredTarget *t   = user;
    DocTab          *tab = DocTabIsPristine(DocTabsActive(t->tabs)) ? DocTabsActive(t->tabs)
                                                                    : DocTabsAdd(t->tabs, t->recovery);
    if (tab == NULL) return false;   // no caben más: la copia se ofrecerá otra vez
    char error[256];
    if (!DocFileLoad(&tab->doc, copyPath, error, sizeof error)) {
        char problem[600];
        snprintf(problem, sizeof problem, "No se ha podido recuperar la copia:\n%s", error);
        PlatformShowError(problem);
        return false;
    }
    DocTabRestart(tab);
    snprintf(tab->file.path, sizeof tab->file.path, "%s", origin);
    tab->file.savedState = -1;   // lo recuperado cuenta como "sin guardar"
    return true;
}

// Antes de dejar la pestaña activa (cambiar a otra, cerrarla...): se termina lo que esté a
// medias en ella (texto, colocación, conexión, arrastre) y se apunta el último cambio
typedef struct {
    TextEditor    *editor;
    Placement     *placement;
    ConnectTool   *connectTool;
    SelectionTool *selectTool;
    TextInput     *zoomInput;
    DocTabs       *tabs;
} EditTools;

static void LeaveTab(DocTab *tab, const EditTools *t)
{
    SettlePendingEdits(t->editor, &tab->doc, &tab->history);
    PlacementCancel(t->placement);
    ConnectToolCancel(t->connectTool);
    SelectionToolInit(t->selectTool);
    if (t->zoomInput->active) TextInputCancel(t->zoomInput);
}

static void LeaveActiveTab(void *tools)   // (para OpenQueueProcess)
{
    const EditTools *t = tools;
    LeaveTab(DocTabsActive(t->tabs), t);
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
#if defined(NDEBUG)
    SetTraceLogLevel(LOG_WARNING);   // versión final: raylib solo cuenta avisos y errores (no hay consola)
#endif

    // ¿Es la copia que muestra la ventana de atajos? (Entia se lanza así a sí mismo con F1)
    if (argc >= 3 && strcmp(argv[1], HELP_WINDOW_ARG) == 0) {
        unsigned parent  = 0;
        int      monitor = -1;
        sscanf(argv[2], "%u,%d", &parent, &monitor);
        return HelpWindowRun(parent, monitor);
    }

    // Archivos pasados al programa (arrastrados al .exe, "Abrir con"...). Si ya hay un Entia
    // abierto, se le pasan a él (los abre en pestañas) y esta copia termina aquí
    static char startPaths[OPEN_QUEUE_MAX][PLATFORM_PATH_MAX];
    PlatformSetArgs(argc, argv);
    int startCount = PlatformGetArgs(startPaths, OPEN_QUEUE_MAX);
    if (PlatformInstanceForward(startPaths, startCount)) return 0;

    SettingsLoad();   // preferencias guardadas (entia.cfg): imán, rejilla, modo oscuro, tamaño...
    AppWindowOpen(SettingsGet()->uiScale);
    PlatformInstanceListen(GetWindowHandle());   // (para recibir lo que abran otras copias)
    FontsLoad();
    ScrollInit();
    RecentLoad();     // lista de diagramas recientes (recientes.txt)

    Settings  *prefs     = SettingsGet();
    int        activeTab = 1;            // 0 = Archivo, 1 = Inicio, 2 = Opciones, 3 = Ayuda
    Tool       tool      = TOOL_SELECT;

    Placement placement;
    PlacementInit(&placement);

    SelectionTool selectTool;
    SelectionToolInit(&selectTool);

    TextEditor editor;
    TextEditorInit(&editor);

    ConnectTool connectTool;
    ConnectToolInit(&connectTool);

    Ribbon ribbon;
    RibbonInit(&ribbon);

    // Extensiones (carpeta "extensiones" junto al programa; sin ella, nada). Sus controles
    // salen en la pestaña Extensiones (que solo aparece si hay alguna), un grupo por cada una
    ExtensionsLoad();
    UiSetExtensionsTab(ExtensionsCount() > 0);
    {
        const char *labels[RIBBON_EXT_MAX], *tips[RIBBON_EXT_MAX];
        int n = ExtensionsToggleCount();
        if (n > RIBBON_EXT_MAX) n = RIBBON_EXT_MAX;
        for (int i = 0; i < n; i++) { labels[i] = ExtensionsToggleLabel(i); tips[i] = ExtensionsToggleTooltip(i); }
        RibbonSetExtensionToggles(&ribbon, labels, tips, n);
        const char *numLabels[RIBBON_EXTNUM_MAX], *numTips[RIBBON_EXTNUM_MAX];
        n = ExtensionsNumberCount();
        if (n > RIBBON_EXTNUM_MAX) n = RIBBON_EXTNUM_MAX;
        for (int i = 0; i < n; i++) { numLabels[i] = ExtensionsNumberLabel(i); numTips[i] = ExtensionsNumberTooltip(i); }
        RibbonSetExtensionNumbers(&ribbon, numLabels, numTips, n);
        const char *choiceLabels[RIBBON_EXTCHOICE_MAX], *choiceTips[RIBBON_EXTCHOICE_MAX];
        n = ExtensionsChoiceCount();
        if (n > RIBBON_EXTCHOICE_MAX) n = RIBBON_EXTCHOICE_MAX;
        for (int i = 0; i < n; i++) {
            choiceLabels[i] = ExtensionsChoiceLabel(i);
            choiceTips[i]   = ExtensionsChoiceTooltip(i);
            const char *options[RIBBON_CHOICE_OPTIONS_MAX];
            int         optionCount = ExtensionsChoiceOptionCount(i);
            for (int k = 0; k < optionCount && k < RIBBON_CHOICE_OPTIONS_MAX; k++) options[k] = ExtensionsChoiceOption(i, k);
            RibbonSetExtensionChoiceOptions(&ribbon, i, options, optionCount);
        }
        RibbonSetExtensionChoices(&ribbon, choiceLabels, choiceTips, n);
        const char *names[RIBBON_EXTGROUP_MAX];
        int toggles[RIBBON_EXTGROUP_MAX], numbers[RIBBON_EXTGROUP_MAX], choices[RIBBON_EXTGROUP_MAX];
        int groups = ExtensionsCount() < RIBBON_EXTGROUP_MAX ? ExtensionsCount() : RIBBON_EXTGROUP_MAX;
        for (int g = 0; g < groups; g++) {
            names[g]   = ExtensionsName(g);
            toggles[g] = ExtensionsToggleCountOf(g);
            numbers[g] = ExtensionsNumberCountOf(g);
            choices[g] = ExtensionsChoiceCountOf(g);
        }
        RibbonSetExtensionGroups(&ribbon, names, toggles, numbers, choices, groups);
    }
    Vector2 lastMousePos = { 0 };   // (para decir a las extensiones si se está usando Entia)

    Clipboard clipboard;
    ClipboardInit(&clipboard);

    // Para detectar el doble clic sobre un símbolo o una conexión
    double lastClickTime = -1.0;
    int    lastClickId   = -1;

    // Campo para escribir el porcentaje de zoom (máx. 3 cifras, solo números)
    TextInput zoomInput = { 0 };
    zoomInput.maxLength  = 3;
    zoomInput.digitsOnly = true;

    // Recuperación automática: copia tras cada cambio sin guardar (una por pestaña)
    Recovery recovery;
    RecoveryInit(&recovery);

    // Diagramas abiertos: uno por pestaña. Se empieza con una "Sin título" vacía y, si la vez
    // anterior Entia se cerró de golpe, se ofrece recuperar lo que no se guardó
    DocTabs tabs;
    DocTabsInit(&tabs, &recovery);
    RecoveredTarget recoveredTarget = { &tabs, &recovery };
    RecoveryOffer(&recovery, OpenRecoveredTab, &recoveredTarget);

    TabStrip strip;
    TabStripInit(&strip);

    // Lo que hay que terminar al dejar una pestaña (texto a medias, colocar, conectar...)
    EditTools tools = { &editor, &placement, &connectTool, &selectTool, &zoomInput, &tabs };

    // Diagramas por abrir (los del arranque, primero)
    static OpenQueue openQueue;
    for (int i = 0; i < startCount; i++) OpenQueueAdd(&openQueue, startPaths[i]);
    bool showRecent = false;   // lista de Recientes (se abre tras dibujar el fotograma)
    int  showChoice = -1;      // desplegable de una extensión que hay que abrir (o -1)
    Texture2D recentBackground = { 0 };

    // Peticiones que se atienden al principio del fotograma siguiente (abrir, cerrar...)
    bool    wantNew = false, wantOpen = false;
    DocTab *closing[DOC_TABS_MAX];   // pestañas por cerrar, en orden (se pregunta si hay cambios)
    int     closingCount = 0;
    bool    quitting     = false;    // al acabar de cerrarlas, se sale de Entia
    DocTab *shownTab     = NULL;     // la que se dibujó en el fotograma anterior

    // Ventana de atajos (F1: otra copia de Entia, ver help.h) y ventana "Acerca de"
    PlatformProcess helpWindow = { 0 };
    bool      showAbout = false;
    Texture2D aboutBackground = { 0 };

    // Arrastre del borde del panel de símbolos
    bool   resizingPanel  = false;
    float  panelGrabDelta = 0.0f;   // distancia entre el ratón y el borde al empezar
    double lastEdgeClick  = -1.0;   // doble clic en el borde: ancho por defecto

    double lastInput = 0.0;   // última vez que llegó algo (ratón, teclado...)

    Layout L = LayoutCompute((int)ceilf(UiScreenWidth()), (int)ceilf(UiScreenHeight()), prefs->panelWidth);

    for (;;)
    {
        // Cerrar la ventana (X): se pregunta por cada pestaña con cambios sin guardar (se
        // muestra antes de preguntar). "Cancelar" en cualquiera de ellas sigue en la app
        if (WindowShouldClose()) {
            AppCancelClose();
            LeaveTab(DocTabsActive(&tabs), &tools);
            quitting     = true;
            closingCount = 0;
            for (int i = 0; i < tabs.count; i++)
                if (FileStateIsDirty(&tabs.items[i]->file, &tabs.items[i]->history))
                    closing[closingCount++] = tabs.items[i];
        }

        ThemeUpdate(GetFrameTime());   // transición entre modo claro y oscuro
        if (IdleHadInput()) lastInput = GetTime();

        // Tamaño de la interfaz: si se cambió en Opciones, o la ventana pasó a una pantalla con
        // otra escala de Windows (en automático)
        AppWindowUpdateScale(prefs->uiScale);

        // ===== 1) Calcular zonas =====
        L = LayoutCompute((int)ceilf(UiScreenWidth()), (int)ceilf(UiScreenHeight()), prefs->panelWidth);
        bool ctrl     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        bool keysFree = !zoomInput.active && !RibbonIsTyping(&ribbon);   // (no se escribe en un campo)

        // ===== Pestañas: cambiar, abrir y cerrar (antes de usar el diagrama activo) =====
        {
            DocTab *before = DocTabsActive(&tabs);
            int     target = tabs.active;

            // Fila de pestañas: clic para cambiar, X o botón central para cerrar, + para abrir otra
            TabStripAction tact = TabStripUpdate(&strip, L.docTabs, &tabs);
            if (tact.kind == TABSTRIP_ACTIVATE) target = tact.index;
            if (tact.kind == TABSTRIP_NEW)      wantNew = true;
            if (tact.kind == TABSTRIP_MOVE) {   // arrastrada a otro sitio (sigue siendo la activa)
                DocTabsMove(&tabs, tact.index, tact.to);
                target = tabs.active;
            }
            if (tact.kind == TABSTRIP_CLOSE && closingCount < DOC_TABS_MAX && !quitting)
                closing[closingCount++] = tabs.items[tact.index];

            // Ctrl+Tab / Ctrl+Mayús+Tab: siguiente y anterior · Ctrl+W: cerrar la activa
            if (ctrl && keysFree && (IsKeyPressed(KEY_TAB) || IsKeyPressedRepeat(KEY_TAB))) {
                bool back = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
                target = (tabs.active + (back ? tabs.count - 1 : 1)) % tabs.count;
            }
            if (ctrl && keysFree && IsKeyPressed(KEY_W) && closingCount < DOC_TABS_MAX && !quitting)
                closing[closingCount++] = before;

            if (target != tabs.active) {
                LeaveTab(before, &tools);
                DocTabsActivate(&tabs, target);
            }

            // Pestaña nueva (Ctrl+N, +, Archivo > Nuevo)
            if (wantNew) {
                wantNew = false;
                LeaveTab(DocTabsActive(&tabs), &tools);
                if (DocTabsAdd(&tabs, &recovery) == NULL) {
                    NoticeShow(TOAST_WARNING, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
                }
            }

            // Abrir (Ctrl+O, Archivo > Abrir): se elige el archivo y se apunta para abrirlo
            if (wantOpen) {
                wantOpen = false;
                DocTab *current = DocTabsActive(&tabs);
                LeaveTab(current, &tools);
                char path[PLATFORM_PATH_MAX];
                if (DocTabsFull(&tabs) && !DocTabIsPristine(current)) {
                    NoticeShow(TOAST_WARNING, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
                } else if (PlatformOpenDialog(path, sizeof path)) {
                    OpenQueueAdd(&openQueue, path);
                }
            }

            // Archivos soltados sobre la ventana y los que manda otra copia de Entia; después, se
            // abre todo lo apuntado (cada uno en su pestaña; si ya está abierto, se va a la suya)
            OpenQueueCollect(&openQueue);
            if (openQueue.count > 0 && !quitting && closingCount == 0)
                OpenQueueProcess(&openQueue, &tabs, &recovery, LeaveActiveTab, &tools);

            // Cerrar pestañas: si tienen cambios, primero se muestran y luego se pregunta
            while (closingCount > 0) {
                int index = -1;
                for (int i = 0; i < tabs.count; i++) if (tabs.items[i] == closing[0]) index = i;
                if (index < 0) {   // ya no existe
                    memmove(closing, closing + 1, (size_t)(--closingCount) * sizeof closing[0]);
                    continue;
                }
                DocTab *tab = tabs.items[index];
                if (index == tabs.active)
                    LeaveTab(tab, &tools);
                if (FileStateIsDirty(&tab->file, &tab->history)) {
                    // Que se vea antes de preguntar: se pasa a ella y se pregunta en el siguiente fotograma
                    if (index != tabs.active) {
                        LeaveTab(DocTabsActive(&tabs), &tools);
                        DocTabsActivate(&tabs, index);
                        break;
                    }
                    if (shownTab != tab) break;
                    char name[256];
                    DocTabName(tab, name, sizeof name);
                    if (!FileStateConfirmDiscard(&tab->file, &tab->doc, &tab->history, name)) {
                        closingCount = 0;   // "Cancelar": no se cierra nada más (ni Entia)
                        quitting     = false;
                        break;
                    }
                }
                memmove(closing, closing + 1, (size_t)(--closingCount) * sizeof closing[0]);
                if (!quitting) DocTabsClose(&tabs, index, &recovery);   // (al salir, se liberan al final)
            }
            if (quitting && closingCount == 0) break;   // todo guardado o descartado: salir
        }

        // El diagrama de la pestaña activa (todo lo de abajo trabaja con él)
        DocTab     *tab       = DocTabsActive(&tabs);
        Document   *doc       = &tab->doc;
        History    *history   = &tab->history;
        Selection  *selection = &tab->selection;
        FileState  *file      = &tab->file;
        CanvasView *view      = &tab->view;
        EditTarget  edit      = { doc, history, selection, &editor, &clipboard };
        if (tab != shownTab) lastClickId = -1;   // un doble clic no vale entre dos pestañas

        // Recién abierta o creada: la hoja entera se ajusta al espacio disponible
        if (tab->needsFit) {
            tab->needsFit  = false;
            tab->shownPage = doc->page;
            CanvasViewFit(view, L.canvas, PageGetSize(doc->page));
        }
        Vector2      pageSize = PageGetSize(doc->page);
        Vector2      mouse    = GetMousePosition();
        ZoomControls zc       = UiStatusZoomControls(L.statusBar);

        Vector2      world    = GetScreenToWorld2D(mouse, CanvasViewCamera(view, L.canvas));
        bool         overCanvas = CheckCollisionPointRec(mouse, L.canvas);

        // F1: abrir o cerrar la ventana de atajos
        if (IsKeyPressed(KEY_F1)) ToggleHelpWindow(&helpWindow);

        // ¿Se está escribiendo en algún campo? Entonces los atajos de una letra no actúan
        bool typing = zoomInput.active || editor.active || RibbonIsTyping(&ribbon);

        // ===== 2) Entrada =====
        // Escritura del porcentaje de zoom
        if (zoomInput.active && TextInputUpdate(&zoomInput) == TEXTINPUT_CONFIRMED && zoomInput.length > 0)
            CanvasViewSetZoom(view, L.canvas, (float)atoi(zoomInput.buffer) / 100.0f);

        // Escritura del texto de un símbolo
        if (editor.active) TextEditorUpdate(&editor, doc);

        // Enter o F2 con un símbolo o una conexión seleccionados: empezar a escribir
        if (!typing && selection->count == 1 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_F2)))
            TextEditorBegin(&editor, doc, selection->ids[0]);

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
            else                                     SelClear(selection);
        }

        // Atajos que cambian el diagrama o las preferencias (shortcuts.h). Mientras se mueve algo
        // con las flechas, no se apunta en el historial (todo el recorrido es un solo paso)
        bool nudging = false;
        if (!typing) ShortcutsEdit(&edit, &nudging);

        // Atajos de archivo (funcionan también mientras se escribe en un símbolo: el texto se
        // termina antes)
        RibbonItem fileAction = (zoomInput.active || RibbonIsTyping(&ribbon)) ? RB_NONE : ShortcutsFile(typing);

        // Pestañas del menú (Archivo / Inicio / Opciones / Ayuda)
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int menuTab = UiMenuTabAt(L.menuBar, mouse);
            if (menuTab >= 0) activeTab = menuTab;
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
            L          = LayoutCompute((int)ceilf(UiScreenWidth()), (int)ceilf(UiScreenHeight()), prefs->panelWidth);
            overCanvas = CheckCollisionPointRec(mouse, L.canvas);
            world      = GetScreenToWorld2D(mouse, CanvasViewCamera(view, L.canvas));
        }

        // Botones de la pestaña activa
        RibbonState ribbonState = ActionsRibbonState(history, tool, selection, doc, &clipboard, PlatformProcessRunning(&helpWindow));

        {
            RibbonAction act = RibbonUpdate(&ribbon, L.ribbon, activeTab, &ribbonState);
            if (act.item >= RB_NEW && act.item <= RB_COPY_IMAGE) fileAction = act.item;
            ActionsEdit(act, &ribbonState, &edit);   // los que cambian el diagrama
            ActionsPreference(act.item);              // preferencias y extensiones
            switch (act.item) {
                case RB_SELECT:
                case RB_HAND:
                    tool = (act.item == RB_HAND) ? TOOL_HAND : TOOL_SELECT;
                    PlacementCancel(&placement);
                    ConnectToolCancel(&connectTool);
                    break;
                case RB_SHORTCUTS: ToggleHelpWindow(&helpWindow); break;
                case RB_ABOUT:     showAbout = true;       break;
                case RB_RECENT:    showRecent = true;      break;
                case RB_EXTCHOICE_0: case RB_EXTCHOICE_1: case RB_EXTCHOICE_2: case RB_EXTCHOICE_3:
                    showChoice = act.item - RB_EXTCHOICE_0;
                    break;
                default: break;
            }
        }

        // Acciones de archivo (de la pestaña Archivo o de los atajos)
        if (fileAction != RB_NONE) {
            SettlePendingEdits(&editor, doc, history);
            if (fileAction == RB_NEW)       wantNew  = true;   // pestaña nueva y abrir: al principio
            else if (fileAction == RB_OPEN) wantOpen = true;   // del fotograma siguiente
            else                            FileActionRun(fileAction, doc, history, file);
            pageSize = PageGetSize(doc->page);
        }

        // La hoja ha cambiado de tamaño (Opciones, deshacer, abrir...): se ve entera otra vez
        if (doc->page != tab->shownPage) {
            tab->shownPage = doc->page;
            pageSize  = PageGetSize(doc->page);
            CanvasViewFit(view, L.canvas, pageSize);
        }

        // Ctrl+0: ajustar la hoja a la ventana · Ctrl+1: ajustar a la selección (sin selección, a
        // todo lo dibujado). (Ctrl+Mayús+0 no sirve: Windows lo reserva para cambiar de idioma del teclado)
        if (ctrl && (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)))
            CanvasViewFit(view, L.canvas, pageSize);
        if (ctrl && !typing && (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1))) {
            Rectangle zone;
            if (SelBounds(selection, doc, &zone))       CanvasViewFitRect(view, L.canvas, zone);
            else if (DocContentBounds(doc, &zone))      CanvasViewFitRect(view, L.canvas, zone);
        }

        // Clics en el control de zoom de la barra inferior
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            // Clic fuera del porcentaje mientras se escribe: se cancela la edición
            if (zoomInput.active && !CheckCollisionPointRec(mouse, zc.label))
                TextInputCancel(&zoomInput);

            if      (CheckCollisionPointRec(mouse, zc.fit))   CanvasViewFit(view, L.canvas, pageSize);
            else if (CheckCollisionPointRec(mouse, zc.minus)) CanvasViewZoomStep(view, L.canvas, -1);
            else if (CheckCollisionPointRec(mouse, zc.plus))  CanvasViewZoomStep(view, L.canvas, +1);
            else if (CheckCollisionPointRec(mouse, zc.label) && !zoomInput.active) {
                char current[8];
                snprintf(current, sizeof current, "%d", CanvasViewZoomPercent(view));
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
                if (overCanvas && TextEditorIsOverShape(&editor, doc, world)) {
                    TextEditorClickAt(&editor, doc, world);   // clic dentro: mover el cursor ahí
                    clickConsumed = true;
                } else {
                    TextEditorCommit(&editor, doc);           // clic fuera: terminar
                }
            } else if (overCanvas && tool == TOOL_SELECT && !PlacementIsActive(&placement) &&
                       !ConnectToolIsArmed(&connectTool)) {
                // (sobre un punto de la selección, el clic es para la herramienta)
                // Lo que hay bajo el ratón: etiqueta (está encima), símbolo o línea de una conexión
                int id = -1;
                if (!SelectionToolOverHandle(selection, doc, L.canvas, view)) {
                    int label = DocHitTestLabel(doc, world);
                    int index = (label < 0) ? DocHitTest(doc, world) : -1;
                    int conn  = (label < 0 && index < 0)
                              ? DocHitTestConnection(doc, world, CONN_DOUBLE_CLICK_HIT / view->zoom) : -1;
                    if (label >= 0)      id = doc->conns[label].id;
                    else if (index >= 0) id = doc->shapes[index].id;
                    else if (conn >= 0)  id = doc->conns[conn].id;
                }
                if (id >= 0 && id == lastClickId && GetTime() - lastClickTime < 0.4) {
                    SelSetSingle(selection, id);
                    clickConsumed = TextEditorBegin(&editor, doc, id);
                    lastClickId   = -1;
                } else {
                    lastClickId   = id;
                    lastClickTime = GetTime();
                }
            }
        }

        // Seleccionar texto arrastrando el ratón (tras pulsar dentro del texto que se edita)
        if (editor.active) TextEditorMouseUpdate(&editor, doc, world);

        // Panel: desplazamiento con la rueda si no cabe todo
        PaletteUpdate(L.leftPanel);

        // Colocar símbolos desde el panel (al elegir uno se vuelve a la herramienta cursor).
        // El símbolo recién colocado queda seleccionado
        bool wasPlacing = PlacementIsActive(&placement);
        bool placed = PlacementUpdate(&placement, L.leftPanel, L.canvas, view, doc);
        if (placed) SelSetSingle(selection, doc->shapes[doc->count - 1].id);

        // Crear conexiones (el tipo elegido en el panel sigue activo hasta pulsar Esc o C).
        // La conexión recién creada queda seleccionada
        bool wasConnecting = ConnectToolIsArmed(&connectTool);
        int  connected = ConnectToolUpdate(&connectTool, L.leftPanel, L.canvas, view, doc);
        if (connected >= 0) SelSetSingle(selection, connected);

        // Elegir una figura cancela la conexión, y al revés
        if (!wasConnecting && ConnectToolIsArmed(&connectTool)) PlacementCancel(&placement);
        if (!wasPlacing && PlacementIsActive(&placement))       ConnectToolCancel(&connectTool);
        if (PlacementIsActive(&placement) || ConnectToolIsArmed(&connectTool)) tool = TOOL_SELECT;

        // Seleccionar y mover (solo con el cursor, sin colocar, conectar ni escribir)
        if (!placed && !clickConsumed && !editor.active && !PlacementIsActive(&placement) &&
            !ConnectToolIsArmed(&connectTool) && tool == TOOL_SELECT)
            SelectionToolUpdate(&selectTool, selection, doc, L.canvas, view);

        // Lienzo: rueda, touchpad y arrastre
        CanvasViewUpdate(view, L.canvas, pageSize, tool);

        // Historial: cuando no hay nada a medias (ratón suelto, sin escribir), se guarda
        // el estado si ha cambiado. Así un arrastre o una edición de texto cuentan como un solo paso
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !editor.active && !nudging)
            HistoryTrack(history, doc);

        // Extensiones: su fotograma (y sus avisos, si los hay)
        {
            Vector2 m = GetMousePosition();
            bool active = m.x != lastMousePos.x || m.y != lastMousePos.y || GetKeyPressed() != 0 ||
                          IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ||
                          IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) || ScrollGetMove().x != 0.0f ||
                          ScrollGetMove().y != 0.0f;
            lastMousePos = m;
            float s = UiScale();   // (las extensiones trabajan en píxeles reales de la ventana)
            ExtensionsFrame(active, (int)(L.canvas.x * s), (int)(L.canvas.y * s),
                            (int)(L.canvas.width * s), (int)(L.canvas.height * s));
            bool warning;
            char text[300];
            if (ExtensionsTakeNotice(text, sizeof text, &warning))
                NoticeShow(warning ? TOAST_WARNING : TOAST_OK, "%s", text);
        }

        // Preferencias: se guardan en entia.cfg en cuanto cambian (así la ventana de atajos cambia
        // de tema a la vez). El ancho del panel, al terminar de arrastrar su borde (no a cada paso)
        if (!resizingPanel && SettingsChanged()) SettingsSave();

        // Copia de recuperación tras cada cambio (o se borra si ya está todo guardado)
        for (int i = 0; i < tabs.count; i++)
            RecoveryUpdate(&recovery, &tabs.items[i]->recovery, &tabs.items[i]->doc,
                           &tabs.items[i]->history, &tabs.items[i]->file);

        // Cursor del ratón según lo que se esté haciendo
        int cursor = MOUSE_CURSOR_DEFAULT;
        if (resizingPanel || (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && OverPanelEdge(L.leftPanel, mouse)))
            cursor = MOUSE_CURSOR_RESIZE_EW;
        else if (view->panning || (tool == TOOL_HAND && overCanvas))  cursor = MOUSE_CURSOR_RESIZE_ALL;
        else if (PlacementIsActive(&placement) && overCanvas)  cursor = MOUSE_CURSOR_CROSSHAIR;
        else if (ConnectToolIsArmed(&connectTool) && overCanvas) cursor = MOUSE_CURSOR_CROSSHAIR;
        else if (editor.active && overCanvas && TextEditorIsOverShape(&editor, doc, world))
            cursor = MOUSE_CURSOR_IBEAM;
        else if (tool == TOOL_SELECT) {
            int c = SelectionToolCursor(&selectTool, selection, doc, L.canvas, view);
            if (c >= 0) cursor = c;
        }
        AppWindowSetCursor(cursor);

        // Texto de la barra de estado: el aviso, o la ayuda de lo que se está haciendo
        char status[320];
        StatusTextBuild(status, sizeof status, tool, &editor, &connectTool, &placement, selection, doc);

        // La barra se dibuja con el estado ya actualizado (tras deshacer, borrar...)
        ribbonState = ActionsRibbonState(history, tool, selection, doc, &clipboard, PlatformProcessRunning(&helpWindow));

        // Nombre del diagrama activo en el título de la ventana (con * si hay cambios sin guardar;
        // en las pestañas, rojo si hay cambios y verde si está guardado)
        char docName[256];
        DocTabName(tab, docName, sizeof docName);
        bool dirty = FileStateIsDirty(file, history);
        AppWindowSetTitle(docName, dirty);

        // ===== 3) Dibujar =====
        UiBeginDrawing();
            ClearBackground(COL_WINDOW_BG);
            UiDrawTopBar(L.menuBar, L.ribbon, activeTab);
            RibbonDraw(&ribbon, &ribbonState);
            UiDrawLeftPanel(L.leftPanel);
            PaletteDraw(L.leftPanel, ConnectToolIsArmed(&connectTool)
                                     ? ConnectToolHighlightIndex(&connectTool)
                                     : PlacementHighlightIndex(&placement));
            UiDrawCanvasArea(L.canvas);
            TabStripDraw(&strip, &tabs);
            CanvasDraw(view, L.canvas, doc);
            SelectionToolDraw(&selectTool, selection, doc, L.canvas, view);
            TextEditorDraw(&editor, doc, L.canvas, view);
            ConnectToolDraw(&connectTool, L.canvas, view, doc);
            UiDrawStatusBar(L.statusBar, CanvasViewZoomPercent(view), status, &zoomInput);
            PlacementDrawPreview(&placement, L.canvas, view, doc);   // encima de todo
            NoticeDraw(L.canvas);   // aviso de "Guardado", "Exportado"...: aparece y se va suavemente

            if (!showRecent && showChoice < 0) {   // encima de todo (no detrás de las listas)
                RibbonDrawTooltip(&ribbon);
                PaletteDrawTooltip(L.leftPanel);
            }
            TabStripDrawTooltip(&strip, &tabs);
            ExtensionsDrawOverlays();      // lo que muestren las extensiones, encima de todo

            ScrollEndFrame();   // los movimientos de rueda de este fotograma ya se han usado
            if (showAbout) aboutBackground = AboutCaptureBackground();   // el fotograma, para verlo detrás
            else if (showRecent || showChoice >= 0) recentBackground = AboutCaptureBackground();
        EndDrawing();
        shownTab = tab;   // (para cerrar una pestaña con cambios: se pregunta cuando ya se ve)

        // Acerca de: ventana modal con su propio bucle (vuelve al cerrarla)
        if (showAbout) {
            showAbout = false;
            AboutRun(aboutBackground);
            AppWindowCursorChanged(MOUSE_CURSOR_DEFAULT);   // AboutRun lo deja así
        }

        // Recientes: lista desplegable con su propio bucle (vuelve al elegir o cerrarla)
        if (showRecent) {
            showRecent = false;
            int pick = RecentMenuRun(recentBackground, ribbon.rects[RB_RECENT]);
            AppWindowCursorChanged(MOUSE_CURSOR_DEFAULT);   // (RecentMenuRun también)
            if (pick == RECENT_MENU_CLEAR) RecentClear();
            else if (pick >= 0)            OpenQueueAdd(&openQueue, RecentGet(pick));
        }

        // Desplegable de una extensión: igual, con su propio bucle
        if (showChoice >= 0) {
            int         index = showChoice;
            const char *options[RIBBON_CHOICE_OPTIONS_MAX];
            int         count = ExtensionsChoiceOptionCount(index);
            if (count > RIBBON_CHOICE_OPTIONS_MAX) count = RIBBON_CHOICE_OPTIONS_MAX;
            for (int k = 0; k < count; k++) options[k] = ExtensionsChoiceOption(index, k);
            showChoice = -1;
            ChoiceMenuRun(recentBackground, ribbon.rects[RB_EXTCHOICE_0 + index], options, count,
                          ExtensionsChoiceSelected(index), AcceptExtensionChoice, &index);
            AppWindowCursorChanged(MOUSE_CURSOR_DEFAULT);
        }

        // ===== 4) Reposo: si no se toca nada ni hay nada moviéndose, se espera =====
        {
            double now  = GetTime();
            bool   busy = now - lastInput < ACTIVE_LINGER || ThemeIsAnimating() || ExtensionsShowingOverlay() ||
                          wantNew || wantOpen || openQueue.count > 0 || closingCount > 0 || quitting;
            double wait = (ExtensionsCount() > 0) ? IDLE_WAIT_EXTENSIONS : IDLE_WAIT;

            // El aviso: se mueve al aparecer y al irse; entre medias, quieto
            if (NoticeAnimating()) busy = true;
            if (NoticeSecondsToChange() < wait) wait = NoticeSecondsToChange();
            // Escribiendo: el cursor de texto parpadea cada medio segundo
            if (editor.active || zoomInput.active || RibbonIsTyping(&ribbon)) {
                double blink = 0.5 - fmod(now, 0.5) + 0.005;
                if (blink < wait) wait = blink;
            }
            if (!busy) IdleWait(wait);
        }
    }

    if (SettingsChanged()) SettingsSave();
    PlatformProcessKill(&helpWindow);   // la ventana de atajos se cierra con Entia
    ExtensionsUnload();                 // (antes de cerrar la ventana: sueltan sus texturas)
    DocTabsFree(&tabs);            // cierre normal: también borra las copias de recuperación
    RecoveryShutdown(&recovery);
    ClipboardFree(&clipboard);
    FontsUnload();
    PlatformInstanceStop();
    CloseWindow();
    return 0;
}
