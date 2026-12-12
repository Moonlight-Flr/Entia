// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include "raylib.h"

// Preferencias de edición de la aplicación (no del diagrama). Más adelante se podrán cambiar
// también desde la pestaña Opciones y se guardarán en el archivo de configuración
typedef struct {
    bool magnet;       // imán: guías de alineación y ángulos rectos (tecla I)
    bool grid;         // rejilla visible, y los centros se ajustan a ella (tecla G)
    bool shrinkText;   // al encoger un símbolo, la letra se reduce (hasta el mínimo)
    bool closedArrow;  // punta de flecha cerrada (triángulo relleno) en vez de abierta
    bool darkMode;     // interfaz oscura (la hoja sigue siendo blanca)
    int  panelWidth;   // ancho del panel de símbolos (se cambia arrastrando su borde)
    bool cropExport;   // exportar "solo el diagrama" (recortado a lo dibujado)
    int  uiScale;      // tamaño de la interfaz en %: 0 = automático (el de Windows), o 100..200
} Settings;

#define GRID_STEP_MM 5.0f   // separación de la rejilla (milímetros)

// Preferencias actuales (se pueden leer y cambiar desde cualquier módulo)
Settings *SettingsGet(void);

// Archivo de configuración "entia.cfg" (texto, clave=valor), en la carpeta de datos de Entia.
// Si no existe o falta algo, se usan los valores por defecto
void      SettingsLoad(void);
bool      SettingsSave(void);

// ¿Han cambiado desde la última vez que se cargaron o guardaron?
bool      SettingsChanged(void);

// ¿Se mantiene pulsado Alt? (anula el imán y la rejilla mientras se arrastra)
bool      SettingsSnapOverride(void);

// Separación de la rejilla en unidades del lienzo
float     GridStep(void);

// Punto más cercano de la rejilla
Vector2   GridSnap(Vector2 p);

#endif
