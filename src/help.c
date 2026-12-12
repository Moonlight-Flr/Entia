// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "help.h"
#include "theme.h"
#include "fonts.h"
#include "ui.h"
#include "scroll.h"
#include "settings.h"
#include "platform.h"
#include "uiscale.h"
#include "idle.h"

#define PAD            18.0f    // margen alrededor de la lista
#define COL_GAP        14.0f    // separación entre columnas
#define FONT           13
#define LINE_H         18.0f
#define SECTION_FONT   15
#define SECTION_H      32.0f    // título de sección
#define SECTION_GAP     6.0f    // espacio después de cada sección
#define ROW_GAP         6.0f    // espacio entre filas
#define MAX_LINES       8       // líneas de una celda como mucho
#define MAX_ROWS       20       // filas de una sección como mucho
#define BAR_W           6.0f    // barra de desplazamiento
#define SCROLL_STEP    48.0f

#define WINDOW_W      520       // tamaño inicial de la ventana
#define WINDOW_H      760
#define ALIVE_EVERY     0.5     // segundos entre comprobaciones de si Entia sigue abierto
#define THEME_EVERY     0.1     // segundos entre comprobaciones del modo claro u oscuro

// ---------- Contenido (igual que docs/ATAJOS.md: si se cambia uno, cambiar el otro) ----------
typedef struct { const char *keys, *action; } HelpRow;
typedef struct { const char *title; HelpRow rows[MAX_ROWS]; } HelpSection;

static const HelpSection SECTIONS[] = {
    { "Archivo", {
        { "Ctrl + N", "Diagrama nuevo, en una pestaña nueva" },
        { "Ctrl + O", "Abrir un diagrama .entia (en una pestaña nueva; si ya está abierto, va a su pestaña)" },
        { "Ctrl + S", "Guardar (la primera vez pregunta dónde)" },
        { "Ctrl + Mayús + S", "Guardar como" },
        { "Ctrl + E", "Exportar a PDF" },
        { "Ctrl + Mayús + C", "Copiar el diagrama como imagen (para pegarlo en Word, apuntes...)" },
        { "Soltar archivos .entia sobre la ventana", "Abrirlos (cada uno en su pestaña)" },
        { NULL, NULL } } },
    { "Pestañas", {
        { "Ctrl + Tab / Ctrl + Mayús + Tab", "Pestaña siguiente / anterior" },
        { "Ctrl + W", "Cerrar la pestaña (pregunta si hay cambios sin guardar)" },
        { "Clic en la X de una pestaña, o botón central", "Cerrarla" },
        { "Clic en el +", "Pestaña nueva (como mucho 8 abiertas)" },
        { "Arrastrar una pestaña a un lado", "Cambiarla de sitio" },
        { NULL, NULL } } },
    { "Herramientas", {
        { "C", "Herramienta cursor (seleccionar y mover). También cancela colocar o conectar" },
        { "H", "Herramienta mano (arrastrar el lienzo). También cancela colocar o conectar" },
        { "Esc", "Por orden: cancela colocar un símbolo → suelta el origen de la conexión → desactiva la herramienta de conexión → quita la selección" },
        { NULL, NULL } } },
    { "Lienzo y zoom", {
        { "Rueda", "Desplazar arriba y abajo" },
        { "Mayús + rueda", "Desplazar a los lados" },
        { "Touchpad, dos dedos", "Desplazar en cualquier dirección" },
        { "Ctrl + rueda / pellizco en el touchpad", "Zoom hacia el cursor" },
        { "Botón central + arrastrar", "Mover el lienzo (con cualquier herramienta)" },
        { "Ctrl + 0", "Ajustar la hoja a la ventana" },
        { "Ctrl + 1", "Ajustar a lo seleccionado (sin selección, a todo lo dibujado)" },
        { "Doble clic en el % del zoom", "Escribir el zoom a mano" },
        { NULL, NULL } } },
    { "Panel de símbolos", {
        { "Arrastrar el borde derecho del panel", "Cambiar su ancho (de 180 a 420 píxeles; se recuerda)" },
        { "Doble clic en ese borde", "Volver al ancho de siempre (250)" },
        { "Dejar el ratón sobre un símbolo", "Qué representa (ayuda)" },
        { NULL, NULL } } },
    { "Selección", {
        { "Clic", "Seleccionar un símbolo, una conexión o una etiqueta" },
        { "Mayús + clic / Ctrl + clic", "Añadir o quitar de la selección" },
        { "Arrastrar en vacío", "Recuadro de selección" },
        { "Ctrl + A", "Seleccionar todo" },
        { "Supr", "Borrar lo seleccionado" },
        { NULL, NULL } } },
    { "Portapapeles (fuera del texto)", {
        { "Ctrl + C", "Copiar los símbolos seleccionados (y las conexiones entre ellos)" },
        { "Ctrl + X", "Cortar" },
        { "Ctrl + V", "Pegar (cada vez un poco más desplazado; mantener pulsado repite)" },
        { "Ctrl + D", "Duplicar (sin tocar el portapapeles)" },
        { NULL, NULL } } },
    { "Mover, redimensionar y girar", {
        { "Arrastrar un símbolo", "Moverlo (con guías de alineación si el imán está activo)" },
        { "Flechas", "Mover lo seleccionado 1 mm (mantener pulsado repite)" },
        { "Mayús + flechas", "Mover lo seleccionado 5 mm" },
        { "Arrastrar un punto de la esquina", "Redimensionar manteniendo la proporción" },
        { "Arrastrar un punto de un lado", "Cambiar solo el ancho o solo el alto" },
        { "Ctrl + arrastrar un punto", "Redimensionar desde el centro (crecen los dos lados a la vez)" },
        { "Arrastrar el punto de giro (triángulo ES)", "Girar" },
        { "Mayús al girar", "Girar de 15° en 15°" },
        { "I", "Activar o desactivar el imán (guías y ángulos rectos)" },
        { "G", "Mostrar u ocultar la rejilla (los centros se ajustan a ella)" },
        { "Alt mientras se arrastra", "Anular el imán y la rejilla en ese momento" },
        { NULL, NULL } } },
    { "Conexiones (con una conexión seleccionada)", {
        { "Arrastrar la línea", "Mover ese tramo en paralelo (sin girarlo)" },
        { "Arrastrar el rombo del centro de un tramo", "Crear un doblez" },
        { "Arrastrar un doblez", "Moverlo" },
        { "Doble clic en un doblez", "Quitarlo" },
        { "Arrastrar un extremo (círculo)", "Deslizarlo por el borde del símbolo" },
        { "Doble clic en un extremo", "Volver a calcularlo automáticamente" },
        { "O", "Activar o desactivar el modo ortogonal" },
        { "R", "Restablecer: quitar los dobleces y dejar los extremos y la etiqueta automáticos" },
        { "Doble clic en la línea / Enter / F2", "Escribir la etiqueta" },
        { "Arrastrar la etiqueta", "Moverla (queda unida a su línea)" },
        { NULL, NULL } } },
    { "Texto (símbolos y etiquetas)", {
        { "Doble clic en un símbolo / Enter / F2", "Empezar a escribir (todo el texto queda seleccionado)" },
        { "Enter", "Terminar" },
        { "Mayús + Enter", "Nueva línea" },
        { "Esc", "Cancelar (vuelve el texto anterior)" },
        { "Clic", "Colocar el cursor" },
        { "Doble clic", "Seleccionar la palabra" },
        { "Triple clic", "Seleccionar todo el texto" },
        { "Arrastrar", "Seleccionar con el ratón" },
        { "Mayús + clic", "Ampliar la selección hasta ahí" },
        { "← → ↑ ↓", "Mover el cursor" },
        { "Ctrl + ← →", "Saltar de palabra en palabra" },
        { "Inicio / Fin", "Principio o final de la línea" },
        { "Ctrl + Inicio / Fin", "Principio o final del texto" },
        { "Mayús + cualquiera de los anteriores", "Ampliar la selección" },
        { "Retroceso / Supr", "Borrar (lo seleccionado o una letra)" },
        { "Ctrl + Retroceso / Ctrl + Supr", "Borrar la palabra anterior o la siguiente" },
        { "Ctrl + A", "Seleccionar todo el texto" },
        { "Ctrl + C / Ctrl + X / Ctrl + V", "Copiar, cortar y pegar" },
        { NULL, NULL } } },
    { "Historial", {
        { "Ctrl + Z", "Deshacer (mantener pulsado repite)" },
        { "Ctrl + Y / Ctrl + Mayús + Z", "Rehacer" },
        { NULL, NULL } } },
    { "Ayuda", {
        { "F1", "Abrir o cerrar la ventana de atajos (también con F1 o Esc dentro de ella)" },
        { "Rueda, flechas, Re Pág / Av Pág, Inicio / Fin", "Recorrer la ventana de atajos" },
        { NULL, NULL } } },
};
#define SECTION_COUNT ((int)(sizeof SECTIONS / sizeof SECTIONS[0]))

// ---------- Medidas de la lista ----------

static float Clampf(float v, float lo, float hi) { return (v < lo) ? lo : (v > hi) ? hi : v; }

// Columna del atajo: algo más de un tercio del ancho
static float KeyWidth(float width) { return Clampf((width - 2 * PAD) * 0.36f, 120.0f, 230.0f); }
static float ActionWidth(float width) { return width - 2 * PAD - KeyWidth(width) - COL_GAP; }

// Alto de cada fila, calculado una vez por ancho (al cambiar el tamaño de la ventana se rehace)
static float rowHeights[SECTION_COUNT][MAX_ROWS];
static float cachedWidth = -1.0f;
static float cachedTotal = 0.0f;

static void Measure(float width)
{
    if (width == cachedWidth) return;
    cachedWidth = width;
    UiLine lines[MAX_LINES];
    float  total = PAD;
    for (int s = 0; s < SECTION_COUNT; s++) {
        total += SECTION_H;
        for (int i = 0; SECTIONS[s].rows[i].keys != NULL; i++) {
            int a = UiWrapText(SECTIONS[s].rows[i].keys,   FONT, KeyWidth(width),    lines, MAX_LINES);
            int b = UiWrapText(SECTIONS[s].rows[i].action, FONT, ActionWidth(width), lines, MAX_LINES);
            rowHeights[s][i] = ((a > b) ? a : b) * LINE_H + ROW_GAP;
            total += rowHeights[s][i];
        }
        total += SECTION_GAP;
    }
    cachedTotal = total + PAD;
}

// Alto total de la lista de atajos con ese ancho
static float HelpListHeight(float width)
{
    Measure(width);
    return cachedTotal;
}

// Dibuja la parte de la lista de atajos que cae dentro de 'area'
static void HelpListDraw(Rectangle area, float scroll)
{
    Measure(area.width);
    float keyX = area.x + PAD, actionX = keyX + KeyWidth(area.width) + COL_GAP;
    float y    = area.y + PAD - scroll;
    UiLine lines[MAX_LINES];

    UiBeginScissor(area);
    for (int s = 0; s < SECTION_COUNT; s++) {
        if (y + SECTION_H > area.y && y < area.y + area.height)
            DrawUiText(SECTIONS[s].title, keyX, y + 8, SECTION_FONT, COL_ACCENT);
        y += SECTION_H;
        for (int i = 0; SECTIONS[s].rows[i].keys != NULL; i++) {
            const HelpRow *r = &SECTIONS[s].rows[i];
            float h = rowHeights[s][i];
            if (y + h > area.y && y < area.y + area.height) {   // solo lo que se ve
                int n = UiWrapText(r->keys, FONT, KeyWidth(area.width), lines, MAX_LINES);
                for (int k = 0; k < n && k < MAX_LINES; k++)
                    UiDrawLine(lines[k], keyX, y + k * LINE_H, FONT, COL_TEXT);
                n = UiWrapText(r->action, FONT, ActionWidth(area.width), lines, MAX_LINES);
                for (int k = 0; k < n && k < MAX_LINES; k++)
                    UiDrawLine(lines[k], actionX, y + k * LINE_H, FONT, COL_TEXT_MUTED);
            }
            y += h;
        }
        y += SECTION_GAP;
    }
    UiEndScissor();
}

// ---------- La ventana ----------

// Tamaño de la interfaz: el mismo que Entia (el elegido en Opciones o el de Windows)
static float WantedScale(void)
{
    int   percent = SettingsGet()->uiScale;
    float s       = (percent == 0) ? UiSystemScale() : percent / 100.0f;
    return (s < UI_SCALE_MIN) ? UI_SCALE_MIN : (s > UI_SCALE_MAX) ? UI_SCALE_MAX : s;
}

int HelpWindowRun(unsigned parentPid, int monitor)
{
    SettingsLoad();   // solo para el modo claro u oscuro (esta copia nunca guarda entia.cfg)

    // Sin quitarle el foco a Entia: se puede seguir trabajando sin hacer clic antes
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_UNFOCUSED);
    InitWindow(WINDOW_W, WINDOW_H, "Entia - Atajos de teclado y ratón");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    FontsLoad();
    ScrollInit();

    // Siempre igual al abrirse: a la derecha de la pantalla donde está Entia, casi de arriba abajo
    // (si el usuario la cambió de tamaño o la puso al lado, al cerrarla y abrirla vuelve a esto)
    if (monitor < 0 || monitor >= GetMonitorCount()) monitor = GetCurrentMonitor();
    Vector2 mp = GetMonitorPosition(monitor);
    float   s  = WantedScale();
    UiScaleSet(s);
    SetWindowMinSize((int)(340 * s), (int)(240 * s));
    int     w  = (int)(WINDOW_W * s), h = (int)(WINDOW_H * s);
    if (h > GetMonitorHeight(monitor) - 140) h = GetMonitorHeight(monitor) - 140;
    SetWindowSize(w, h);
    SetWindowPosition((int)mp.x + GetMonitorWidth(monitor) - w - 40, (int)mp.y + 70);

    float  scroll       = 0.0f;
    bool   draggingBar  = false;
    float  grabOffset   = 0.0f;
    double nextAlive    = 0.0, nextTheme = 0.0;

    while (!WindowShouldClose()) {
        double now = GetTime();
        ThemeUpdate(GetFrameTime());

        // Si Entia ya no está, esta ventana también se cierra (se mira cada medio segundo);
        // y si se cambió el modo claro u oscuro, se aplica (se mira cada décima: casi a la vez)
        if (now >= nextAlive) {
            nextAlive = now + ALIVE_EVERY;
            if (!PlatformProcessAlive(parentPid)) break;
        }
        if (now >= nextTheme) {
            nextTheme = now + THEME_EVERY;
            SettingsLoad();
            float want = WantedScale(), old = UiScale();
            if (fabsf(want - old) > 0.001f) {   // se cambió el tamaño de la interfaz: crece o mengua igual
                UiScaleSet(want);
                SetWindowMinSize((int)(340 * want), (int)(240 * want));
                SetWindowSize((int)(GetScreenWidth() * want / old), (int)(GetScreenHeight() * want / old));
            }
        }
        if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_ESCAPE)) break;
        // Desplazamiento: rueda, teclas y barra
        Rectangle list  = { 0, 0, (float)UiScreenWidth() - BAR_W - 4, (float)UiScreenHeight() };
        float     total = HelpListHeight(list.width);
        float     max   = (total > list.height) ? total - list.height : 0.0f;
        float     page  = list.height - 3 * LINE_H;
        scroll -= ScrollGetMove().y * SCROLL_STEP;
        if (IsKeyPressed(KEY_DOWN)      || IsKeyPressedRepeat(KEY_DOWN))      scroll += 3 * LINE_H;
        if (IsKeyPressed(KEY_UP)        || IsKeyPressedRepeat(KEY_UP))        scroll -= 3 * LINE_H;
        if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressedRepeat(KEY_PAGE_DOWN)) scroll += page;
        if (IsKeyPressed(KEY_PAGE_UP)   || IsKeyPressedRepeat(KEY_PAGE_UP))   scroll -= page;
        if (IsKeyPressed(KEY_HOME)) scroll = 0.0f;
        if (IsKeyPressed(KEY_END))  scroll = max;

        Rectangle bar = { 0 };
        if (max > 0.0f) {
            float barH = fmaxf(30.0f, list.height * (list.height / total));
            float barY = (list.height - barH) * (scroll / max);
            bar = (Rectangle){ (float)UiScreenWidth() - BAR_W - 3, barY, BAR_W, barH };
            Vector2 mouse = GetMousePosition();
            Rectangle grab = { bar.x - 6, bar.y, bar.width + 9, bar.height };   // algo más ancha para acertar
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, grab)) {
                draggingBar = true;
                grabOffset  = mouse.y - bar.y;
            }
            if (draggingBar) {
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
                    scroll = (mouse.y - grabOffset) / (list.height - barH) * max;
                else
                    draggingBar = false;
            }
        }
        scroll = Clampf(scroll, 0.0f, max);

        UiBeginDrawing();
            ClearBackground(COL_PANEL);
            HelpListDraw(list, scroll);
            if (max > 0.0f) {
                Rectangle b = { bar.x, bar.y + 3, bar.width, bar.height - 6 };
                UiDrawPanel(b, draggingBar ? COL_TEXT_MUTED : COL_PANEL_BORDER, BLANK, BAR_W / 2);
            }
            ScrollEndFrame();
        EndDrawing();

        // En reposo (sin tocar nada ni cambiar de tema) se espera hasta la próxima comprobación
        if (!IdleHadInput() && !ThemeIsAnimating() && !draggingBar) IdleWait(THEME_EVERY);
    }

    FontsUnload();
    CloseWindow();
    return 0;
}
