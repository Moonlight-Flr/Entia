// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdlib.h>
#include "fonts.h"
#include "embedded_fonts.h"
#include "uiscale.h"

#define UI_CACHE_MAX  32      // tamaños de letra de interfaz distintos que se guardan
#define DOC_BAKE_SIZE  64     // resolución a la que se prepara la fuente del diagrama

// ---------- Caracteres que se preparan en cada fuente ----------
// ASCII + Latin-1 (tildes, ñ, ü, ¿, ¡, º...) + algunos signos tipográficos habituales
static int codepoints[95 + 96 + 16];
static int codepointCount = 0;

static void BuildCodepoints(void)
{
    static const int extras[] = {
        0x2013, 0x2014,                   // – —
        0x2018, 0x2019, 0x201C, 0x201D,   // ‘ ’ “ ”
        0x2022, 0x2026, 0x20AC, 0x2212,   // • … € −
        0x2190, 0x2191, 0x2192, 0x2193    // ← ↑ → ↓
    };

    codepointCount = 0;
    for (int c = 32;  c <= 126; c++) codepoints[codepointCount++] = c;
    for (int c = 160; c <= 255; c++) codepoints[codepointCount++] = c;
    for (int i = 0; i < (int)(sizeof extras / sizeof extras[0]); i++)
        codepoints[codepointCount++] = extras[i];
}

static Font LoadEmbedded(const unsigned char *data, unsigned int size, int pixelSize)
{
    Font f = LoadFontFromMemory(".ttf", data, (int)size, pixelSize, codepoints, codepointCount);
    if (f.texture.id == 0) return GetFontDefault();   // si algo falla, al menos se ve texto
    // Las letras ya están en la textura: la copia de cada una en memoria no hace falta para
    // dibujar ni medir texto (solo la usan funciones de raylib que Entia no usa), así que se suelta
    for (int i = 0; i < f.glyphCount; i++) {
        UnloadImage(f.glyphs[i].image);
        f.glyphs[i].image = (Image){ 0 };
    }
    return f;
}

// ---------- Fuente de interfaz: una versión por tamaño, creada la primera vez que se pide ----------
typedef struct { int size; Font font; } UiFontEntry;

static UiFontEntry uiCache[UI_CACHE_MAX];
static int         uiCacheCount = 0;
static float       uiCacheScale = 0.0f;   // escala de la interfaz con la que se prepararon

static void UnloadUiFonts(void)
{
    Font def = GetFontDefault();
    for (int i = 0; i < uiCacheCount; i++)
        if (uiCache[i].font.texture.id != def.texture.id) UnloadFont(uiCache[i].font);
    uiCacheCount = 0;
}

// Cada tamaño se prepara a su tamaño real en pantalla (tamaño × escala de la interfaz): así,
// al ampliar la interfaz, las letras siguen nítidas. Si cambia la escala, se preparan de nuevo
static Font UiFont(int size)
{
    if (UiScale() != uiCacheScale) {
        UnloadUiFonts();
        uiCacheScale = UiScale();
    }
    for (int i = 0; i < uiCacheCount; i++)
        if (uiCache[i].size == size) return uiCache[i].font;

    // Caché llena (no debería pasar con 32): se usa la de tamaño más parecido
    // (antes se usaba la última, aunque fuera muy distinta, y el texto salía borroso)
    if (uiCacheCount == UI_CACHE_MAX) {
        int best = 0;
        for (int i = 1; i < uiCacheCount; i++)
            if (abs(uiCache[i].size - size) < abs(uiCache[best].size - size)) best = i;
        return uiCache[best].font;
    }

    int  pixels = (int)(size * uiCacheScale + 0.5f);
    Font f = LoadEmbedded(font_inter_regular, font_inter_regular_size, pixels < 1 ? 1 : pixels);
    SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    uiCache[uiCacheCount++] = (UiFontEntry){ size, f };
    return f;
}

// ---------- Fuente del diagrama: alta resolución + mipmaps para verse bien a cualquier zoom ----------
static Font docRegular;
static Font docBold;

static Font LoadDocFont(const unsigned char *data, unsigned int size)
{
    Font f = LoadEmbedded(data, size, DOC_BAKE_SIZE);
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
    return f;
}

// Redondea a píxel real entero (con la escala de la interfaz): el texto se ve más nítido
static float Snap(float v)
{
    float s = UiScale();
    return (float)(int)(v * s + 0.5f) / s;
}

// ---------- Funciones públicas ----------

void FontsLoad(void)
{
    BuildCodepoints();
    docRegular = LoadDocFont(font_arimo_regular, font_arimo_regular_size);
    docBold    = LoadDocFont(font_arimo_bold,    font_arimo_bold_size);
}

void FontsUnload(void)
{
    Font def = GetFontDefault();
    UnloadUiFonts();

    if (docRegular.texture.id != def.texture.id) UnloadFont(docRegular);
    if (docBold.texture.id    != def.texture.id) UnloadFont(docBold);
}

void DrawUiText(const char *text, float x, float y, int size, Color color)
{
    DrawTextEx(UiFont(size), text, (Vector2){ Snap(x), Snap(y) }, (float)size, 0.0f, color);
}

float MeasureUiText(const char *text, int size)
{
    return MeasureTextEx(UiFont(size), text, (float)size, 0.0f).x;
}

void DrawDocText(const char *text, float x, float y, float size, bool bold, Color color)
{
    DrawTextEx(bold ? docBold : docRegular, text, (Vector2){ x, y }, size, 0.0f, color);
}

float MeasureDocText(const char *text, float size, bool bold)
{
    return MeasureTextEx(bold ? docBold : docRegular, text, size, 0.0f).x;
}
