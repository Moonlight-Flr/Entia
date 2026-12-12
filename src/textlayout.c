// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <string.h>
#include "textlayout.h"
#include "fonts.h"

#define MEASURE_BUFFER 512

float TextMeasureRange(const char *text, int start, int length, float fontSize, bool bold)
{
    char buffer[MEASURE_BUFFER];
    if (length <= 0) return 0.0f;
    if (length >= MEASURE_BUFFER) length = MEASURE_BUFFER - 1;

    memcpy(buffer, text + start, (size_t)length);
    buffer[length] = '\0';
    return MeasureDocText(buffer, fontSize, bold);
}

static void AddLine(TextLayout *out, const char *text, int start, int length)
{
    if (out->count >= TEXT_LAYOUT_MAX_LINES) {
        out->overflow = true;
        return;
    }
    TextLine *line = &out->lines[out->count++];
    line->start  = start;
    line->length = length;
    line->width  = TextMeasureRange(text, start, length, out->fontSize, out->bold);
    line->x      = 0.0f;
    line->y      = 0.0f;
}

void TextLayoutBuild(TextLayout *out, const char *text, float fontSize, bool bold, float maxWidth)
{
    int n = (int)strlen(text);

    out->count      = 0;
    out->fontSize   = fontSize;
    out->lineHeight = fontSize * TEXT_LINE_SPACING;
    out->bold       = bold;
    out->overflow   = false;

    // Se recorre el texto párrafo a párrafo (separados por '\n')
    int paragraph = 0;
    for (;;) {
        int end = paragraph;
        while (end < n && text[end] != '\n') end++;

        // Dentro del párrafo, se van añadiendo palabras mientras quepan en la línea
        int lineStart = paragraph, lineEnd = paragraph;   // palabras ya aceptadas: [lineStart, lineEnd)
        int i = paragraph;
        while (i < end) {
            int wordStart = i;
            while (wordStart < end && text[wordStart] == ' ') wordStart++;
            if (wordStart >= end) break;
            int wordEnd = wordStart;
            while (wordEnd < end && text[wordEnd] != ' ') wordEnd++;

            bool lineEmpty = (lineEnd == lineStart);
            if (!lineEmpty &&
                TextMeasureRange(text, lineStart, wordEnd - lineStart, fontSize, bold) <= maxWidth) {
                lineEnd = wordEnd;                       // la palabra cabe en esta línea
            } else {
                if (!lineEmpty) AddLine(out, text, lineStart, lineEnd - lineStart);
                lineStart = wordStart;                   // la palabra empieza una línea nueva
                lineEnd   = wordEnd;
                if (TextMeasureRange(text, wordStart, wordEnd - wordStart, fontSize, bold) > maxWidth)
                    out->overflow = true;                // ni sola cabe: palabra demasiado larga
            }
            i = wordEnd;
        }
        AddLine(out, text, lineStart, lineEnd - lineStart);   // última línea (o vacía)

        if (end >= n) break;
        paragraph = end + 1;
    }
}

float TextLayoutHeight(const TextLayout *layout)
{
    return layout->count * layout->lineHeight;
}

float TextLayoutWidth(const TextLayout *layout)
{
    float widest = 0.0f;
    for (int i = 0; i < layout->count; i++)
        if (layout->lines[i].width > widest) widest = layout->lines[i].width;
    return widest;
}
