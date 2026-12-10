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
} Settings;

#define GRID_STEP_MM 5.0f   // separación de la rejilla (milímetros)

// Preferencias actuales (se pueden leer y cambiar desde cualquier módulo)
Settings *SettingsGet(void);

// ¿Se mantiene pulsado Alt? (anula el imán y la rejilla mientras se arrastra)
bool      SettingsSnapOverride(void);

// Separación de la rejilla en unidades del lienzo
float     GridStep(void);

// Punto más cercano de la rejilla
Vector2   GridSnap(Vector2 p);

#endif
