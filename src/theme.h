// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef THEME_H
#define THEME_H

#include <stdbool.h>
#include "raylib.h"

// ---------- Medidas de la interfaz (en píxeles) ----------
#define UI_GAP        8      // separación entre zonas y con los bordes de la ventana
#define UI_RADIUS     6.0f   // radio de las esquinas redondeadas
#define UI_MENU_H     30     // altura de la fila Archivo / Inicio / Opciones
#define UI_RIBBON_H   72     // altura de la zona de botones
#define UI_DOCTABS_H  30     // altura de la fila de pestañas de documentos
#define UI_STATUS_H   28     // altura de la barra de estado
#define UI_PANEL_W    250    // ancho por defecto del panel de símbolos

#define UI_PANEL_MIN_W 180   // ancho mínimo y máximo al arrastrar el borde del panel
#define UI_PANEL_MAX_W 420

// ---------- Colores de la interfaz ----------
// Hay dos paletas (clara y oscura) y se puede cambiar en marcha desde Opciones.
// La hoja y el diagrama no cambian: son el documento, y se exportan siempre igual
typedef struct {
    Color windowBg;      // fondo de la ventana (los huecos)
    Color panel;         // barras y panel
    Color panelBorder;   // bordes finos
    Color hover;         // fondo de un botón bajo el ratón
    Color canvasBg;      // zona alrededor de la hoja
    Color text;
    Color textMuted;
    Color disabled;      // botones no disponibles
    Color accent;        // pestaña activa, selección...
    Color unsaved;       // nombre de archivo sin guardar
    Color saved;         // nombre de archivo guardado
    Color iconFill;      // relleno de los iconos de símbolos del panel
    Color iconStroke;    // trazo de esos iconos
    Color field;         // fondo de los campos donde se escribe (zoom, letra, ancho...)
} UiTheme;                // (solo colores: theme.c los mezcla uno a uno en la transición)

// Colores actuales. Al cambiar de modo se pasa de una paleta a otra poco a poco (un cuarto de
// segundo), así que pueden estar a medio camino
const UiTheme *ThemeGet(void);

// Cambia de modo. La primera vez (al arrancar) es inmediato; después, con transición
void           ThemeSetDark(bool dark);

// Avanza la transición. Llamar una vez por fotograma con GetFrameTime()
void           ThemeUpdate(float dt);
bool           ThemeIsAnimating(void);   // ¿a medio cambiar de claro a oscuro?

#define COL_WINDOW_BG    (ThemeGet()->windowBg)
#define COL_PANEL        (ThemeGet()->panel)
#define COL_PANEL_BORDER (ThemeGet()->panelBorder)
#define COL_HOVER        (ThemeGet()->hover)
#define COL_CANVAS_BG    (ThemeGet()->canvasBg)
#define COL_TEXT         (ThemeGet()->text)
#define COL_TEXT_MUTED   (ThemeGet()->textMuted)
#define COL_DISABLED     (ThemeGet()->disabled)
#define COL_ACCENT       (ThemeGet()->accent)
#define COL_UNSAVED      (ThemeGet()->unsaved)
#define COL_SAVED        (ThemeGet()->saved)
#define COL_ICON_FILL    (ThemeGet()->iconFill)
#define COL_ICON_STROKE  (ThemeGet()->iconStroke)
#define COL_FIELD        (ThemeGet()->field)
#define COL_PAGE         (Color){ 255, 255, 255, 255 }  // la hoja (siempre blanca)
#define COL_GUIDE        (Color){ 225,  50, 140, 255 }  // guías de alineación al mover

// ---------- Colores de los símbolos del diagrama ----------
#define COL_SHAPE_FILL   (Color){ 238, 238, 238, 255 }  // relleno gris claro (como Silberschatz)
#define COL_SHAPE_STROKE (Color){  30,  30,  35, 255 }  // contorno
#define COL_SHAPE_TEXT   (Color){  20,  20,  25, 255 }  // texto

#endif
