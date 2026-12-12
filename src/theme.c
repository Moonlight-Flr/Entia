// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stddef.h>
#include "theme.h"

static const UiTheme LIGHT = {
    .windowBg    = { 222, 225, 230, 255 },
    .panel       = { 248, 248, 250, 255 },
    .panelBorder = { 200, 204, 210, 255 },
    .hover       = { 228, 232, 238, 255 },
    .canvasBg    = { 205, 209, 216, 255 },
    .text        = {  40,  42,  48, 255 },
    .textMuted   = { 110, 115, 125, 255 },
    .disabled    = { 175, 180, 188, 255 },
    .accent      = {  50, 110, 200, 255 },
    .unsaved     = { 200,  40,  40, 255 },
    .saved       = {  30, 140,  60, 255 },
    .iconFill    = { 238, 238, 238, 255 },
    .iconStroke  = {  30,  30,  35, 255 },
    .field       = { 255, 255, 255, 255 },
};

static const UiTheme DARK = {
    .windowBg    = {  30,  32,  37, 255 },
    .panel       = {  43,  46,  53, 255 },
    .panelBorder = {  64,  68,  77, 255 },
    .hover       = {  60,  64,  73, 255 },
    .canvasBg    = {  22,  24,  28, 255 },
    .text        = { 226, 229, 234, 255 },
    .textMuted   = { 150, 156, 166, 255 },
    .disabled    = {  96, 101, 111, 255 },
    .accent      = {  96, 156, 240, 255 },
    .unsaved     = { 240,  95,  95, 255 },
    .saved       = {  95, 205, 125, 255 },
    .iconFill    = {  72,  76,  86, 255 },
    .iconStroke  = { 222, 225, 230, 255 },
    .field       = {  28,  30,  35, 255 },
};

#define TRANSITION_SECONDS 0.25f

static UiTheme        blended;              // lo que se usa al dibujar
static UiTheme        from;                 // colores al empezar la transición
static const UiTheme *target  = &LIGHT;
static float          progress = 1.0f;      // 0 = empieza, 1 = terminada
static bool           started  = false;     // ¿ya se eligió modo alguna vez?

void ThemeSetDark(bool dark)
{
    const UiTheme *next = dark ? &DARK : &LIGHT;
    if (!started) {               // al arrancar: sin transición
        started  = true;
        target   = next;
        blended  = *next;
        progress = 1.0f;
        return;
    }
    if (next == target) return;
    from     = blended;           // desde donde esté (aunque sea a medio camino)
    target   = next;
    progress = 0.0f;
}

const UiTheme *ThemeGet(void)
{
    if (!started) ThemeSetDark(false);   // (por si se dibuja algo antes de cargar la configuración)
    return &blended;
}

void ThemeUpdate(float dt)
{
    if (progress >= 1.0f) return;
    progress += dt / TRANSITION_SECONDS;
    if (progress > 1.0f) progress = 1.0f;
    float t = progress * progress * (3.0f - 2.0f * progress);   // suave al empezar y al acabar

    // UiTheme son solo colores: se mezclan uno a uno
    const Color *a   = (const Color *)&from;
    const Color *b   = (const Color *)target;
    Color       *out = (Color *)&blended;
    for (size_t i = 0; i < sizeof(UiTheme) / sizeof(Color); i++) {
        out[i].r = (unsigned char)(a[i].r + (b[i].r - a[i].r) * t + 0.5f);
        out[i].g = (unsigned char)(a[i].g + (b[i].g - a[i].g) * t + 0.5f);
        out[i].b = (unsigned char)(a[i].b + (b[i].b - a[i].b) * t + 0.5f);
        out[i].a = (unsigned char)(a[i].a + (b[i].a - a[i].a) * t + 0.5f);
    }
}

bool ThemeIsAnimating(void) { return progress < 1.0f; }
