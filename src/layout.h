// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef LAYOUT_H
#define LAYOUT_H

#include "raylib.h"

// Rectángulos de cada zona de la ventana
typedef struct {
    Rectangle menuBar;    // Archivo / Inicio / Opciones / Ayuda
    Rectangle ribbon;     // botones de la pestaña activa
    Rectangle leftPanel;  // panel de símbolos
    Rectangle docTabs;    // pestañas de documentos
    Rectangle canvas;     // lienzo
    Rectangle statusBar;  // barra inferior (zoom, etc.)
} Layout;

// Calcula las zonas según el tamaño actual de la ventana
Layout LayoutCompute(int screenW, int screenH, int panelW);

#endif