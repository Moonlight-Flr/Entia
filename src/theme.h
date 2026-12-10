#ifndef THEME_H
#define THEME_H

#include "raylib.h"

// ---------- Medidas de la interfaz (en píxeles) ----------
#define UI_GAP        8      // separación entre zonas y con los bordes de la ventana
#define UI_RADIUS     6.0f   // radio de las esquinas redondeadas
#define UI_MENU_H     30     // altura de la fila Archivo / Inicio / Opciones
#define UI_RIBBON_H   72     // altura de la zona de botones
#define UI_DOCTABS_H  30     // altura de la fila de pestañas de documentos
#define UI_STATUS_H   28     // altura de la barra de estado
#define UI_PANEL_W    250    // ancho por defecto del panel de símbolos

// ---------- Colores ----------
#define COL_WINDOW_BG    (Color){ 222, 225, 230, 255 }  // fondo de la ventana (los huecos)
#define COL_PANEL        (Color){ 248, 248, 250, 255 }  // barras y panel
#define COL_PANEL_BORDER (Color){ 200, 204, 210, 255 }  // bordes finos
#define COL_HOVER        (Color){ 228, 232, 238, 255 }  // fondo de un botón bajo el ratón
#define COL_CANVAS_BG    (Color){ 205, 209, 216, 255 }  // zona alrededor de la hoja
#define COL_PAGE         (Color){ 255, 255, 255, 255 }  // la hoja
#define COL_TEXT         (Color){  40,  42,  48, 255 }
#define COL_TEXT_MUTED   (Color){ 110, 115, 125, 255 }
#define COL_GUIDE        (Color){ 225,  50, 140, 255 }  // guías de alineación al mover
#define COL_ACCENT       (Color){  50, 110, 200, 255 }  // pestaña activa, selección...
#define COL_UNSAVED      (Color){ 200,  40,  40, 255 }  // nombre de archivo sin guardar
#define COL_SAVED        (Color){  30, 140,  60, 255 }  // nombre de archivo guardado

// ---------- Colores de los símbolos del diagrama ----------
#define COL_SHAPE_FILL   (Color){ 238, 238, 238, 255 }  // relleno gris claro (como Silberschatz)
#define COL_SHAPE_STROKE (Color){  30,  30,  35, 255 }  // contorno
#define COL_SHAPE_TEXT   (Color){  20,  20,  25, 255 }  // texto

#endif
