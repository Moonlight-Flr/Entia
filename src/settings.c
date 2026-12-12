// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"
#include "page.h"
#include "theme.h"
#include "platform.h"

static const Settings DEFAULTS = {
    .magnet      = true,
    .grid        = false,
    .shrinkText  = false,   // por defecto la letra no se reduce al encoger
    .closedArrow = false,   // flecha abierta, como en clase
    .darkMode    = false,
    .panelWidth  = UI_PANEL_W,
    .cropExport  = false,   // por defecto, la hoja entera (como siempre)
    .uiScale     = 0,       // automático: la escala de Windows
};

static Settings settings = DEFAULTS;
static Settings lastSaved;   // para saber si hay cambios que guardar

Settings *SettingsGet(void) { return &settings; }

bool SettingsSnapOverride(void)
{
    return IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
}

float GridStep(void) { return PageMmToUnits(GRID_STEP_MM); }

Vector2 GridSnap(Vector2 p)
{
    float g = GridStep();
    return (Vector2){ roundf(p.x / g) * g, roundf(p.y / g) * g };
}

// ---------- Archivo de configuración ----------

static bool ConfigPath(char *out, size_t size)
{
    char dir[PLATFORM_PATH_MAX - 16];
    if (!PlatformDataDirectory(dir, sizeof dir)) return false;
    snprintf(out, size, "%sentia.cfg", dir);
    return true;
}

static int ClampInt(int v, int lo, int hi) { return (v < lo) ? lo : (v > hi) ? hi : v; }

void SettingsLoad(void)
{
    settings = DEFAULTS;
    char path[PLATFORM_PATH_MAX];
    FILE *f = ConfigPath(path, sizeof path) ? PlatformFopen(path, "rb") : NULL;
    if (f != NULL) {
        char line[256];
        while (fgets(line, sizeof line, f) != NULL) {
            char key[64];
            int  value;
            if (sscanf(line, " %63[^= ] = %d", key, &value) != 2) continue;   // comentarios, líneas raras
            if      (strcmp(key, "iman") == 0)            settings.magnet      = value != 0;
            else if (strcmp(key, "rejilla") == 0)         settings.grid        = value != 0;
            else if (strcmp(key, "reducir_letra") == 0)   settings.shrinkText  = value != 0;
            else if (strcmp(key, "flecha_cerrada") == 0)  settings.closedArrow = value != 0;
            else if (strcmp(key, "modo_oscuro") == 0)     settings.darkMode    = value != 0;
            else if (strcmp(key, "exportar_solo_diagrama") == 0) settings.cropExport = value != 0;
            else if (strcmp(key, "tamano_interfaz") == 0)
                settings.uiScale = (value == 0) ? 0 : ClampInt(value, 100, 200);
            else if (strcmp(key, "ancho_panel") == 0)
                settings.panelWidth = ClampInt(value, UI_PANEL_MIN_W, UI_PANEL_MAX_W);
        }
        fclose(f);
    }
    ThemeSetDark(settings.darkMode);
    lastSaved = settings;
}

bool SettingsSave(void)
{
    lastSaved = settings;   // aunque falle, no se reintenta hasta el próximo cambio
    char path[PLATFORM_PATH_MAX];
    if (!ConfigPath(path, sizeof path)) return false;
    FILE *f = PlatformFopen(path, "wb");
    if (f == NULL) return false;
    fprintf(f, "# Configuración de Entia (se puede borrar: se vuelve a crear con los valores por defecto)\n");
    fprintf(f, "iman = %d\n",           settings.magnet);
    fprintf(f, "rejilla = %d\n",        settings.grid);
    fprintf(f, "reducir_letra = %d\n",  settings.shrinkText);
    fprintf(f, "flecha_cerrada = %d\n", settings.closedArrow);
    fprintf(f, "modo_oscuro = %d\n",    settings.darkMode);
    fprintf(f, "ancho_panel = %d\n",    settings.panelWidth);
    fprintf(f, "exportar_solo_diagrama = %d\n", settings.cropExport);
    fprintf(f, "tamano_interfaz = %d\n", settings.uiScale);   // 0 = automático
    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    return ok;
}

bool SettingsChanged(void)
{
    return memcmp(&settings, &lastSaved, sizeof settings) != 0;
}
