#include <math.h>
#include <ctype.h>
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
#include "doctabs.h"
#include "docfile.h"
#include "tabstrip.h"
#include "extensions.h"
#include "recent.h"
#include "recentmenu.h"
#include "idle.h"
#include "uiscale.h"

#define NOTICE_SECONDS        5.0    // tiempo que se ve el aviso tras guardar o exportar
#define NOTICE_FADE           0.35   // segundos que tarda en aparecer y en desvanecerse
#define ACTIVE_LINGER         0.8    // tras tocar algo, se sigue dibujando a ritmo normal este
                                     // tiempo (para las ayudas que salen al dejar el ratón quieto)
#define IDLE_WAIT             1.0    // en reposo, una vuelta cada segundo como mucho...
#define IDLE_WAIT_EXTENSIONS  0.25   // ...o más a menudo si hay extensiones (llevan su reloj)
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

// ---------- Tamaño de la ventana y de la interfaz ----------
// Tamaño mínimo de la ventana: el mayor de estos dos (si los botones de arriba no caben, la
// barra se desplaza con la rueda o con sus flechas)
#define WINDOW_MIN_PX_W  960   // en píxeles reales...
#define WINDOW_MIN_PX_H  560
#define WINDOW_MIN_W     700   // ...y en unidades de interfaz (con la interfaz grande, algo más)
#define WINDOW_MIN_H     420
#define WINDOW_START_W  1280   // tamaño al abrir Entia (unidades de interfaz)
#define WINDOW_START_H   720
#define SCREEN_MIN_W    1100   // la interfaz no se amplía tanto que la pantalla entera tenga
#define SCREEN_MIN_H     600   // menos que esto (en una de 1920 × 1080, hasta 150 %)

static const int UI_STEPS[] = { 100, 125, 150, 175, 200 };   // tamaños de la interfaz (%)
#define UI_STEP_COUNT ((int)(sizeof UI_STEPS / sizeof UI_STEPS[0]))

// La escala más grande con la que en la pantalla sigue cabiendo una ventana cómoda
static float MaxUiScale(void)
{
    int   m = GetCurrentMonitor();
    float s = fminf((float)GetMonitorWidth(m) / SCREEN_MIN_W, (float)GetMonitorHeight(m) / SCREEN_MIN_H);
    return (s < UI_SCALE_MIN) ? UI_SCALE_MIN : (s > UI_SCALE_MAX) ? UI_SCALE_MAX : s;
}

// La escala que toca: la elegida en Opciones o la de Windows (0), sin pasar de lo que cabe
static float WantedUiScale(int percent)
{
    float want = (percent == 0) ? UiSystemScale() : percent / 100.0f;
    float max  = MaxUiScale();
    return (want > max) ? max : (want < UI_SCALE_MIN) ? UI_SCALE_MIN : want;
}

// Aplica la escala: letras, ratón y tamaño mínimo de la ventana (si queda más pequeña, crece)
static void ApplyUiScale(float scale)
{
    UiScaleSet(scale);
    int minW = (int)fmaxf(WINDOW_MIN_PX_W, WINDOW_MIN_W * scale + 0.5f);
    int minH = (int)fmaxf(WINDOW_MIN_PX_H, WINDOW_MIN_H * scale + 0.5f);
    SetWindowMinSize(minW, minH);
    if (!IsWindowMaximized() && (GetScreenWidth() < minW || GetScreenHeight() < minH))
        SetWindowSize(GetScreenWidth() < minW ? minW : GetScreenWidth(), GetScreenHeight() < minH ? minH : GetScreenHeight());
}

// Botones − y + del tamaño de la interfaz: el siguiente tamaño más pequeño o más grande (0 si no hay)
static int NextUiStep(int direction)
{
    int current = (int)(UiScale() * 100.0f + 0.5f), max = (int)(MaxUiScale() * 100.0f + 0.5f);
    if (direction < 0) {
        for (int i = UI_STEP_COUNT - 1; i >= 0; i--) if (UI_STEPS[i] < current) return UI_STEPS[i];
    } else {
        for (int i = 0; i < UI_STEP_COUNT; i++) if (UI_STEPS[i] > current && UI_STEPS[i] <= max) return UI_STEPS[i];
    }
    return 0;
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
    st.cropExport   = SettingsGet()->cropExport;
    st.helpOpen     = helpOpen;
    st.recentCount  = RecentCount();
    st.uiAuto       = SettingsGet()->uiScale == 0;
    st.uiCanDown    = NextUiStep(-1) != 0;
    st.uiCanUp      = NextUiStep(+1) != 0;
    snprintf(st.uiSizeText, sizeof st.uiSizeText, "%d%%", (int)(UiScale() * 100.0f + 0.5f));
    for (int i = 0; i < ExtensionsToggleCount() && i < RIBBON_EXT_MAX; i++) st.extOn[i] = ExtensionsToggleOn(i);
    for (int i = 0; i < ExtensionsNumberCount() && i < RIBBON_EXTNUM_MAX; i++) {
        ExtensionsNumberText(i, st.extNumText[i], sizeof st.extNumText[i]);
        st.extNumCanDown[i] = ExtensionsNumberCanStep(i, -1);
        st.extNumCanUp[i]   = ExtensionsNumberCanStep(i, +1);
    }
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

// Exportar: pregunta dónde (proponiendo el nombre del diagrama) y escribe el archivo.
// 'pngWidth' = 0 para PDF. Devuelve el mensaje para la barra de estado
static void ExportDiagram(const Document *doc, const FileState *file, int pngWidth,
                          char *notice, size_t noticeSize)
{
    const char *ext = (pngWidth > 0) ? "png" : "pdf";
    char suggested[PLATFORM_PATH_MAX], path[PLATFORM_PATH_MAX];
    FileStateSuggestPath(file, ext, suggested, sizeof suggested);

    bool cropped = SettingsGet()->cropExport;
    bool chosen = (pngWidth > 0)
        ? PlatformSaveDialog("Exportar imagen PNG", "png", "Imagen PNG", suggested, path, sizeof path)
        : PlatformSaveDialog("Exportar a PDF", "pdf", "Documento PDF", suggested, path, sizeof path);
    if (!chosen) return;

    bool ok = (pngWidth > 0) ? ExportPng(doc, path, pngWidth, cropped) : ExportPdf(doc, path, cropped);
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
static void LeaveTab(DocTab *tab, TextEditor *editor, Placement *placement, ConnectTool *connectTool,
                     SelectionTool *selectTool, TextInput *zoomInput)
{
    SettlePendingEdits(editor, &tab->doc, &tab->history);
    PlacementCancel(placement);
    ConnectToolCancel(connectTool);
    SelectionToolInit(selectTool);
    if (zoomInput->active) TextInputCancel(zoomInput);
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

// ---------- Abrir diagramas por su ruta ----------
// (desde la ventana Abrir, Recientes, arrastrando archivos a la ventana o al .exe, o los que
// manda otra copia de Entia). Se apuntan y se abren al principio del fotograma siguiente
#define OPEN_QUEUE_MAX 16

typedef struct {
    char paths[OPEN_QUEUE_MAX][PLATFORM_PATH_MAX];
    int  count;
} OpenQueue;

static void QueueOpen(OpenQueue *q, const char *path)
{
    if (q->count < OPEN_QUEUE_MAX && path[0] != '\0')
        snprintf(q->paths[q->count++], PLATFORM_PATH_MAX, "%s", path);
}

static bool IsEntiaPath(const char *path)
{
    const char *ext = ".entia";
    size_t n = strlen(path), e = strlen(ext);
    if (n <= e) return false;
    for (size_t i = 0; i < e; i++)
        if (tolower((unsigned char)path[n - e + i]) != ext[i]) return false;
    return true;
}

typedef enum { OPEN_DONE, OPEN_FULL, OPEN_NOT_ENTIA, OPEN_MISSING, OPEN_FAILED } OpenOutcome;

// Abre 'path' en una pestaña nueva, o en la activa si es una "Sin título" sin tocar. Si ya
// está abierto, solo se va a su pestaña. (Si el archivo está mal, FileStateLoad ya avisa)
static OpenOutcome OpenDiagram(DocTabs *tabs, Recovery *recovery, const char *path)
{
    if (!IsEntiaPath(path))        return OPEN_NOT_ENTIA;
    if (!PlatformFileExists(path)) return OPEN_MISSING;
    int open = DocTabsFindPath(tabs, path);
    if (open >= 0) {
        DocTabsActivate(tabs, open);
        return OPEN_DONE;
    }
    DocTab *current = DocTabsActive(tabs);
    bool    reuse   = DocTabIsPristine(current);
    DocTab *tab     = reuse ? current : DocTabsAdd(tabs, recovery);
    if (tab == NULL) return OPEN_FULL;
    if (FileStateLoad(&tab->file, &tab->doc, path)) {
        DocTabRestart(tab);
        FileStateOpened(&tab->file, &tab->history);
        return OPEN_DONE;
    }
    if (!reuse) DocTabsClose(tabs, tabs->active, recovery);   // no se pudo: fuera la pestaña
    return OPEN_FAILED;
}

// Nombre del archivo sin carpeta (para los avisos)
static const char *FileNameOf(const char *path)
{
    const char *name = path;
    for (const char *p = path; *p; p++) if (*p == '/' || *p == '\\') name = p + 1;
    return name;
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

    // Archivos pasados al programa (arrastrados al .exe, "Abrir con"...). Si ya hay un Entia
    // abierto, se le pasan a él (los abre en pestañas) y esta copia termina aquí
    static char startPaths[OPEN_QUEUE_MAX][PLATFORM_PATH_MAX];
    PlatformSetArgs(argc, argv);
    int startCount = PlatformGetArgs(startPaths, OPEN_QUEUE_MAX);
    if (PlatformInstanceForward(startPaths, startCount)) return 0;

    // La ventana se crea oculta: antes de mostrarla se ajusta a la escala de la interfaz y se centra
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(WINDOW_START_W, WINDOW_START_H, "Entia - Sin título");
    SettingsLoad();   // preferencias guardadas (entia.cfg): imán, rejilla, modo oscuro, tamaño...
    {
        float scale = WantedUiScale(SettingsGet()->uiScale);
        ApplyUiScale(scale);
        int monitor = GetCurrentMonitor();
        int mw = GetMonitorWidth(monitor), mh = GetMonitorHeight(monitor);
        int w  = (int)(WINDOW_START_W * scale + 0.5f), h = (int)(WINDOW_START_H * scale + 0.5f);
        if (w > mw * 9 / 10) w = mw * 9 / 10;
        if (h > mh * 85 / 100) h = mh * 85 / 100;
        SetWindowSize(w, h);
        Vector2 mp = GetMonitorPosition(monitor);
        SetWindowPosition((int)mp.x + (mw - w) / 2, (int)mp.y + (mh - h) / 2);
        ClearWindowState(FLAG_WINDOW_HIDDEN);
    }
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // Esc no cierra la app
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

    // Extensiones (carpeta "extensiones" junto al programa; sin ella, nada). Sus interruptores
    // salen en la pestaña Opciones
    ExtensionsLoad();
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

    // Diagramas por abrir (los del arranque, primero)
    static OpenQueue openQueue;
    for (int i = 0; i < startCount; i++) QueueOpen(&openQueue, startPaths[i]);
    bool showRecent = false;   // lista de Recientes (se abre tras dibujar el fotograma)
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

    // Aviso temporal en la barra de estado (por ejemplo, "Exportado: ...")
    char      notice[300] = "";
    double    noticeUntil = 0.0;
    ToastKind noticeKind  = TOAST_OK;

    double lastInput = 0.0;   // última vez que llegó algo (ratón, teclado...)

    Layout L = LayoutCompute((int)ceilf(UiScreenWidth()), (int)ceilf(UiScreenHeight()), prefs->panelWidth);

    for (;;)
    {
        // Cerrar la ventana (X): se pregunta por cada pestaña con cambios sin guardar (se
        // muestra antes de preguntar). "Cancelar" en cualquiera de ellas sigue en la app
        if (WindowShouldClose()) {
            AppCancelClose();
            LeaveTab(DocTabsActive(&tabs), &editor, &placement, &connectTool, &selectTool, &zoomInput);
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
        {
            float want = WantedUiScale(prefs->uiScale);
            if (fabsf(want - UiScale()) > 0.001f) ApplyUiScale(want);
        }

        // ===== 1) Calcular zonas =====
        L = LayoutCompute((int)ceilf(UiScreenWidth()), (int)ceilf(UiScreenHeight()), prefs->panelWidth);
        bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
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
            if (ctrlDown && keysFree && (IsKeyPressed(KEY_TAB) || IsKeyPressedRepeat(KEY_TAB))) {
                bool back = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
                target = (tabs.active + (back ? tabs.count - 1 : 1)) % tabs.count;
            }
            if (ctrlDown && keysFree && IsKeyPressed(KEY_W) && closingCount < DOC_TABS_MAX && !quitting)
                closing[closingCount++] = before;

            if (target != tabs.active) {
                LeaveTab(before, &editor, &placement, &connectTool, &selectTool, &zoomInput);
                DocTabsActivate(&tabs, target);
            }

            // Pestaña nueva (Ctrl+N, +, Archivo > Nuevo)
            if (wantNew) {
                wantNew = false;
                LeaveTab(DocTabsActive(&tabs), &editor, &placement, &connectTool, &selectTool, &zoomInput);
                if (DocTabsAdd(&tabs, &recovery) == NULL) {
                    snprintf(notice, sizeof notice, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
                    noticeUntil = GetTime() + NOTICE_SECONDS;
                    noticeKind  = TOAST_WARNING;
                }
            }

            // Abrir (Ctrl+O, Archivo > Abrir): se elige el archivo y se apunta para abrirlo
            if (wantOpen) {
                wantOpen = false;
                DocTab *current = DocTabsActive(&tabs);
                LeaveTab(current, &editor, &placement, &connectTool, &selectTool, &zoomInput);
                char path[PLATFORM_PATH_MAX];
                if (DocTabsFull(&tabs) && !DocTabIsPristine(current)) {
                    snprintf(notice, sizeof notice, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
                    noticeUntil = GetTime() + NOTICE_SECONDS;
                    noticeKind  = TOAST_WARNING;
                } else if (PlatformOpenDialog(path, sizeof path)) {
                    QueueOpen(&openQueue, path);
                }
            }

            // Archivos soltados sobre la ventana, y los que manda otra copia de Entia
            if (IsFileDropped()) {
                FilePathList dropped = LoadDroppedFiles();
                for (unsigned i = 0; i < dropped.count; i++) QueueOpen(&openQueue, dropped.paths[i]);
                UnloadDroppedFiles(dropped);
            }
            {
                char forwarded[PLATFORM_PATH_MAX];
                while (PlatformInstanceTake(forwarded, sizeof forwarded)) QueueOpen(&openQueue, forwarded);
            }

            // Abrir lo apuntado (cada uno en su pestaña; si ya está abierto, se va a la suya)
            if (openQueue.count > 0 && !quitting && closingCount == 0) {
                int notEntia = 0;
                for (int i = 0; i < openQueue.count; i++) {
                    const char *path = openQueue.paths[i];
                    LeaveTab(DocTabsActive(&tabs), &editor, &placement, &connectTool, &selectTool, &zoomInput);
                    OpenOutcome outcome = OpenDiagram(&tabs, &recovery, path);
                    if (outcome == OPEN_DONE) {
                        RecentAdd(path);
                    } else if (outcome == OPEN_NOT_ENTIA) {
                        notEntia++;
                    } else if (outcome == OPEN_MISSING) {
                        RecentRemove(path);
                        snprintf(notice, sizeof notice, "No se encuentra «%.200s»: se ha movido o borrado", FileNameOf(path));
                        noticeUntil = GetTime() + NOTICE_SECONDS;
                        noticeKind  = TOAST_WARNING;
                    } else if (outcome == OPEN_FULL) {
                        snprintf(notice, sizeof notice, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
                        noticeUntil = GetTime() + NOTICE_SECONDS;
                        noticeKind  = TOAST_WARNING;
                        break;   // los demás tampoco caben
                    }
                }
                if (notEntia > 0) {
                    snprintf(notice, sizeof notice, "Solo se pueden abrir diagramas de Entia (.entia)");
                    noticeUntil = GetTime() + NOTICE_SECONDS;
                    noticeKind  = TOAST_WARNING;
                }
                openQueue.count = 0;
            }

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
                    LeaveTab(tab, &editor, &placement, &connectTool, &selectTool, &zoomInput);
                if (FileStateIsDirty(&tab->file, &tab->history)) {
                    // Que se vea antes de preguntar: se pasa a ella y se pregunta en el siguiente fotograma
                    if (index != tabs.active) {
                        LeaveTab(DocTabsActive(&tabs), &editor, &placement, &connectTool, &selectTool, &zoomInput);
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
        if (tab != shownTab) lastClickId = -1;   // un doble clic no vale entre dos pestañas

        // Recién abierta o creada: la hoja entera se ajusta al espacio disponible
        if (tab->needsFit) {
            tab->needsFit  = false;
            tab->shownPage = doc->page;
            CanvasViewFit(view, L.canvas, PageGetSize(doc->page));
        }
        Vector2      pageSize = PageGetSize(doc->page);
        Vector2      mouse    = GetMousePosition();
        bool         ctrl     = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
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

        // Ctrl+Z: deshacer  ·  Ctrl+Y o Ctrl+Mayús+Z: rehacer (manteniendo pulsado se repite)
        if (!typing && ctrl) {
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            bool keyZ  = IsKeyPressed(KEY_Z) || IsKeyPressedRepeat(KEY_Z);
            bool keyY  = IsKeyPressed(KEY_Y) || IsKeyPressedRepeat(KEY_Y);
            bool done  = false;
            if (keyZ && !shift)        done = HistoryUndo(history, doc);
            else if (keyY || keyZ)     done = HistoryRedo(history, doc);
            if (done) SelPrune(selection, doc);   // quitar de la selección lo que ya no existe
        }

        // Flechas: mover lo seleccionado 1 mm (con Mayús, 5 mm). Manteniendo pulsado se repite,
        // y todo el movimiento cuenta como un solo paso para deshacer
        bool nudging = false;
        if (!typing && !ctrl && selection->count > 0) {
            float   step = PageMmToUnits(IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? 5.0f : 1.0f);
            Vector2 move = { 0, 0 };
            if (IsKeyPressed(KEY_LEFT)  || IsKeyPressedRepeat(KEY_LEFT))  move.x -= step;
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) move.x += step;
            if (IsKeyPressed(KEY_UP)    || IsKeyPressedRepeat(KEY_UP))    move.y -= step;
            if (IsKeyPressed(KEY_DOWN)  || IsKeyPressedRepeat(KEY_DOWN))  move.y += step;
            if (move.x != 0.0f || move.y != 0.0f) SelNudge(selection, doc, move);
            nudging = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN);
        }

        // R: restablecer las conexiones seleccionadas (sin dobleces, extremos y etiqueta automáticos)
        if (!typing && !ctrl && IsKeyPressed(KEY_R)) SelResetConnections(selection, doc);

        // O: modo ortogonal (solo tramos horizontales y verticales) en las conexiones seleccionadas
        if (!typing && !ctrl && IsKeyPressed(KEY_O)) SelToggleOrthogonal(selection, doc);

        // I: activar o desactivar el imán (guías de alineación y ángulos rectos)
        if (!typing && !ctrl && IsKeyPressed(KEY_I)) SettingsGet()->magnet = !SettingsGet()->magnet;

        // G: mostrar u ocultar la rejilla (con ella, los centros se ajustan a sus puntos)
        if (!typing && !ctrl && IsKeyPressed(KEY_G)) SettingsGet()->grid = !SettingsGet()->grid;

        // Ctrl+C copiar · Ctrl+X cortar · Ctrl+V pegar · Ctrl+D duplicar
        // (mientras se escribe, Ctrl+C/X/V son del texto: los gestiona el editor)
        bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        if (!typing && ctrl && !shiftDown && IsKeyPressed(KEY_C)) ClipboardCopy(&clipboard, selection, doc);
        if (!typing && ctrl && IsKeyPressed(KEY_X) && ClipboardCopy(&clipboard, selection, doc))
            SelDelete(selection, doc);
        if (!typing && ctrl && (IsKeyPressed(KEY_V) || IsKeyPressedRepeat(KEY_V)))
            ClipboardPaste(&clipboard, doc, selection);
        if (!typing && ctrl && IsKeyPressed(KEY_D)) SelDuplicate(selection, doc);

        // Supr: borrar los seleccionados  ·  Ctrl+A: seleccionar todo
        if (!typing && IsKeyPressed(KEY_DELETE)) SelDelete(selection, doc);
        if (!typing && ctrl && IsKeyPressed(KEY_A)) SelSelectAll(selection, doc);

        // Archivo: Ctrl+N nuevo · Ctrl+O abrir · Ctrl+S guardar · Ctrl+Mayús+S guardar como.
        // (Funcionan también mientras se escribe en un símbolo: el texto se termina antes)
        RibbonItem fileAction = RB_NONE;
        if (ctrl && !zoomInput.active && !RibbonIsTyping(&ribbon)) {
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            if (IsKeyPressed(KEY_N)) fileAction = RB_NEW;
            if (IsKeyPressed(KEY_O)) fileAction = RB_OPEN;
            if (IsKeyPressed(KEY_S)) fileAction = shift ? RB_SAVE_AS : RB_SAVE;
            if (IsKeyPressed(KEY_E)) fileAction = RB_EXPORT_PDF;
            if (shift && IsKeyPressed(KEY_C) && !typing) fileAction = RB_COPY_IMAGE;   // (Ctrl+C sin Mayús: copiar símbolos)
        }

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
        RibbonState ribbonState = MakeRibbonState(history, tool, selection, doc, &clipboard, PlatformProcessRunning(&helpWindow));

        {
            RibbonAction act = RibbonUpdate(&ribbon, L.ribbon, activeTab, &ribbonState);
            if (act.item >= RB_NEW && act.item <= RB_COPY_IMAGE) fileAction = act.item;
            if (act.item == RB_CROP_EXPORT) prefs->cropExport = !prefs->cropExport;
            switch (act.item) {
                case RB_UNDO:
                case RB_REDO:
                    if (editor.active) TextEditorCommit(&editor, doc);
                    if ((act.item == RB_UNDO) ? HistoryUndo(history, doc) : HistoryRedo(history, doc))
                        SelPrune(selection, doc);
                    break;
                case RB_SELECT:
                case RB_HAND:
                    tool = (act.item == RB_HAND) ? TOOL_HAND : TOOL_SELECT;
                    PlacementCancel(&placement);
                    ConnectToolCancel(&connectTool);
                    break;
                case RB_PASTE:      ClipboardPaste(&clipboard, doc, selection); break;
                case RB_CUT:        if (ClipboardCopy(&clipboard, selection, doc)) SelDelete(selection, doc); break;
                case RB_COPY:       ClipboardCopy(&clipboard, selection, doc); break;
                case RB_DUPLICATE:  SelDuplicate(selection, doc); break;
                case RB_DELETE:     SelDelete(selection, doc); break;
                case RB_FONT_MINUS: SelSetFontSize(selection, doc, 0.0f, -1.0f); break;
                case RB_FONT_PLUS:  SelSetFontSize(selection, doc, 0.0f, +1.0f); break;
                case RB_FONT_FIELD: SelSetFontSize(selection, doc, act.value, 0.0f); break;
                case RB_FONT_ALL:   DocSetAllFontSize(doc, ribbonState.info.fontSize); break;
                case RB_WIDTH_FIELD:  SelSetSize(selection, doc, PageMmToUnits(act.value), 0.0f); break;
                case RB_HEIGHT_FIELD: SelSetSize(selection, doc, 0.0f, PageMmToUnits(act.value)); break;
                case RB_SAME_SIZE:    SelEqualizeSize(selection, doc); break;
                case RB_UL_SOLID:   SelToggleUnderline(selection, doc, UNDERLINE_SOLID);  break;
                case RB_UL_DASHED:  SelToggleUnderline(selection, doc, UNDERLINE_DASHED); break;
                case RB_DOUBLE:     SelToggleDoubleLine(selection, doc); break;
                case RB_ARROW:      SelToggleArrow(selection, doc); break;
                case RB_ORTHO:      SelToggleOrthogonal(selection, doc); break;
                case RB_CONN_RESET: SelResetConnections(selection, doc); break;
                case RB_GRID:       SettingsGet()->grid       = !SettingsGet()->grid;       break;
                case RB_MAGNET:     SettingsGet()->magnet     = !SettingsGet()->magnet;     break;
                case RB_SHRINK:     SettingsGet()->shrinkText = !SettingsGet()->shrinkText; break;
                case RB_PAGE_A5:
                case RB_PAGE_A4:
                case RB_PAGE_A3: {   // se puede deshacer; lo que quedaría fuera se mete en la hoja
                    PageSize page = (act.item == RB_PAGE_A5) ? PAGE_A5 : (act.item == RB_PAGE_A4) ? PAGE_A4 : PAGE_A3;
                    if (page != doc->page) DocSetPage(doc, page);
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
                case RB_UI_MINUS:
                case RB_UI_PLUS: {
                    int step = NextUiStep(act.item == RB_UI_MINUS ? -1 : +1);
                    if (step != 0) prefs->uiScale = step;
                    break;
                }
                case RB_UI_AUTO:   // de automático a fijo (el tamaño actual), o al revés
                    prefs->uiScale = (prefs->uiScale == 0) ? (int)(UiScale() * 100.0f + 0.5f) : 0;
                    break;
                case RB_EXT_0: case RB_EXT_1: case RB_EXT_2: case RB_EXT_3:
                case RB_EXT_4: case RB_EXT_5: case RB_EXT_6: case RB_EXT_7:
                    ExtensionsToggleFlip(act.item - RB_EXT_0);
                    break;
                case RB_ALIGN_LEFT:   SelAlign(selection, doc, ALIGN_LEFT);   break;
                case RB_ALIGN_CENTER: SelAlign(selection, doc, ALIGN_CENTER); break;
                case RB_ALIGN_RIGHT:  SelAlign(selection, doc, ALIGN_RIGHT);  break;
                case RB_ALIGN_TOP:    SelAlign(selection, doc, ALIGN_TOP);    break;
                case RB_ALIGN_MIDDLE: SelAlign(selection, doc, ALIGN_MIDDLE); break;
                case RB_ALIGN_BOTTOM: SelAlign(selection, doc, ALIGN_BOTTOM); break;
                case RB_DISTRIBUTE_H: SelDistribute(selection, doc, true);    break;
                case RB_DISTRIBUTE_V: SelDistribute(selection, doc, false);   break;
                case RB_EXTNUM_MINUS_0: case RB_EXTNUM_MINUS_1: case RB_EXTNUM_MINUS_2: case RB_EXTNUM_MINUS_3:
                    ExtensionsNumberStep((act.item - RB_EXTNUM_MINUS_0) / 2, -1);
                    break;
                case RB_EXTNUM_PLUS_0: case RB_EXTNUM_PLUS_1: case RB_EXTNUM_PLUS_2: case RB_EXTNUM_PLUS_3:
                    ExtensionsNumberStep((act.item - RB_EXTNUM_PLUS_0) / 2, +1);
                    break;
                case RB_ABOUT:     showAbout = true;       break;
                case RB_RECENT:    showRecent = true;      break;
                default: break;
            }
        }

        // Acciones de archivo (de la pestaña Archivo o de los atajos)
        if (fileAction != RB_NONE) {
            SettlePendingEdits(&editor, doc, history);
            switch (fileAction) {
                case RB_SAVE:
                case RB_SAVE_AS:
                    if (FileStateSave(file, doc, history, fileAction == RB_SAVE_AS)) {
                        RecentAdd(file->path);
                        char name[256];
                        FileStateName(file, name, sizeof name);
                        snprintf(notice, sizeof notice, "Guardado: %.250s.entia", name);
                        noticeUntil = GetTime() + NOTICE_SECONDS;
                        noticeKind  = TOAST_OK;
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
                    ExportDiagram(doc, file, width, notice, sizeof notice);
                    if (notice[0] != '\0') { noticeUntil = GetTime() + NOTICE_SECONDS; noticeKind = TOAST_OK; }
                    break;
                }
                case RB_COPY_IMAGE:
                    if (doc->count == 0 && doc->connCount == 0) {
                        snprintf(notice, sizeof notice, "El diagrama está vacío: no hay nada que copiar");
                        noticeKind = TOAST_WARNING;
                    } else if (ExportCopyImage(doc, GetWindowHandle())) {
                        snprintf(notice, sizeof notice, "Diagrama copiado como imagen: ya se puede pegar (Ctrl+V)");
                        noticeKind = TOAST_OK;
                    } else {
                        snprintf(notice, sizeof notice, "No se pudo copiar la imagen (por ahora solo en Windows)");
                        noticeKind = TOAST_WARNING;
                    }
                    noticeUntil = GetTime() + NOTICE_SECONDS;
                    break;
                case RB_NEW:  wantNew  = true; break;   // pestaña nueva: al principio del
                case RB_OPEN: wantOpen = true; break;   // fotograma siguiente
                default: break;
            }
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
            if (ExtensionsTakeNotice(notice, sizeof notice, &warning)) {
                noticeUntil = GetTime() + NOTICE_SECONDS;
                noticeKind  = warning ? TOAST_WARNING : TOAST_OK;
            }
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
        else if (selection->count == 1 && DocFindConnectionById(doc, selection->ids[0]) >= 0)
            snprintf(status, sizeof status,
                     "Conexión  ·  Doble clic o Enter: etiqueta  ·  Arrastra la línea para moverla, el rombo central para doblarla o los extremos  ·  Doble clic en un punto lo quita  ·  O: ortogonal  ·  R: restablecer");
        else if (selection->count == 1)
            snprintf(status, sizeof status, "1 elemento seleccionado  ·  Doble clic o Enter para escribir  ·  Flechas: mover (Mayús: más)  ·  Ctrl al redimensionar: desde el centro  ·  Supr para borrar");
        else if (selection->count > 1)
            snprintf(status, sizeof status, "%d elementos seleccionados  ·  Flechas: mover (Mayús: más)  ·  Ctrl+1: verlos de cerca  ·  Supr para borrar",
                     selection->count);
        else
            snprintf(status, sizeof status,
                     "Herramienta: %s  ·  Imán: %s (I)  ·  Rejilla: %s (G)  ·  Alt al arrastrar los anula  ·  Ctrl+Z deshacer  ·  Ctrl+Y rehacer",
                     (tool == TOOL_HAND) ? "Mano (H)" : "Cursor (C)",
                     SettingsGet()->magnet ? "sí" : "no", SettingsGet()->grid ? "sí" : "no");

        // La barra se dibuja con el estado ya actualizado (tras deshacer, borrar...)
        ribbonState = MakeRibbonState(history, tool, selection, doc, &clipboard, PlatformProcessRunning(&helpWindow));

        // Nombre del diagrama activo en el título de la ventana (con * si hay cambios sin guardar;
        // en las pestañas, rojo si hay cambios y verde si está guardado)
        char docName[256];
        DocTabName(tab, docName, sizeof docName);
        bool dirty = FileStateIsDirty(file, history);
        UpdateWindowTitle(docName, dirty);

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
            // Aviso de "Guardado" o "Exportado": aparece y se desvanece suavemente
            double left = noticeUntil - GetTime(), shown = NOTICE_SECONDS - left;
            if (left > 0.0) {
                double fadeIn  = (shown < NOTICE_FADE) ? shown / NOTICE_FADE : 1.0;
                double fadeOut = (left  < NOTICE_FADE) ? left  / NOTICE_FADE : 1.0;
                UiDrawToast(L.canvas, notice, noticeKind, (float)((fadeIn < fadeOut) ? fadeIn : fadeOut));
            }

            if (!showRecent) {   // encima de todo (no detrás de Recientes)
                RibbonDrawTooltip(&ribbon);
                PaletteDrawTooltip(L.leftPanel);
            }
            TabStripDrawTooltip(&strip, &tabs);
            ExtensionsDrawOverlays();      // lo que muestren las extensiones, encima de todo

            ScrollEndFrame();   // los movimientos de rueda de este fotograma ya se han usado
            if (showAbout) aboutBackground = AboutCaptureBackground();   // el fotograma, para verlo detrás
            else if (showRecent) recentBackground = AboutCaptureBackground();
        EndDrawing();
        shownTab = tab;   // (para cerrar una pestaña con cambios: se pregunta cuando ya se ve)

        // Acerca de: ventana modal con su propio bucle (vuelve al cerrarla)
        if (showAbout) {
            showAbout = false;
            AboutRun(aboutBackground);
            currentCursor = MOUSE_CURSOR_DEFAULT;   // AboutRun lo deja así
        }

        // Recientes: lista desplegable con su propio bucle (vuelve al elegir o cerrarla)
        if (showRecent) {
            showRecent = false;
            int pick = RecentMenuRun(recentBackground, ribbon.rects[RB_RECENT]);
            currentCursor = MOUSE_CURSOR_DEFAULT;
            if (pick == RECENT_MENU_CLEAR) RecentClear();
            else if (pick >= 0)            QueueOpen(&openQueue, RecentGet(pick));
        }

        // ===== 4) Reposo: si no se toca nada ni hay nada moviéndose, se espera =====
        {
            double now  = GetTime();
            bool   busy = now - lastInput < ACTIVE_LINGER || ThemeIsAnimating() || ExtensionsShowingOverlay() ||
                          wantNew || wantOpen || openQueue.count > 0 || closingCount > 0 || quitting;
            double wait = (ExtensionsCount() > 0) ? IDLE_WAIT_EXTENSIONS : IDLE_WAIT;

            // El aviso de abajo: se mueve al aparecer y al irse; entre medias, quieto
            if (now < noticeUntil) {
                double left = noticeUntil - now, shown = NOTICE_SECONDS - left;
                if (shown < NOTICE_FADE || left < NOTICE_FADE) busy = true;
                else if (left - NOTICE_FADE < wait) wait = left - NOTICE_FADE;
            }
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
