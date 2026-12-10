#include <math.h>
#include "settings.h"
#include "page.h"

static Settings settings = {
    .magnet     = true,
    .grid       = false,
    .shrinkText = false,   // por defecto la letra no se reduce al encoger
};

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
