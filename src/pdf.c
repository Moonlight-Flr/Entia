// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pdf.h"
#include "platform.h"

#define PT_PER_UNIT  0.75f           // 72 puntos por pulgada / 96 unidades por pulgada
#define ASCENT       0.905f          // altura de las mayúsculas de Helvetica/Arimo sobre la base (× tamaño)
#define KAPPA        0.5522847f      // para dibujar una elipse con 4 curvas de Bézier

// ---------- Contenido de la página ----------

static void Append(PdfWriter *pdf, const char *fmt, ...)
{
    if (pdf->failed) return;
    char    line[512];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    if (n < 0) return;
    if ((size_t)n >= sizeof line) n = (int)sizeof line - 1;

    if (pdf->length + (size_t)n + 1 > pdf->capacity) {
        size_t newCapacity = (pdf->capacity == 0) ? 16384 : pdf->capacity * 2;
        while (newCapacity < pdf->length + (size_t)n + 1) newCapacity *= 2;
        char *grown = realloc(pdf->data, newCapacity);
        if (grown == NULL) { pdf->failed = true; return; }
        pdf->data     = grown;
        pdf->capacity = newCapacity;
    }
    memcpy(pdf->data + pdf->length, line, (size_t)n);
    pdf->length += (size_t)n;
    pdf->data[pdf->length] = '\0';
}

void PdfBegin(PdfWriter *pdf, float width, float height)
{
    memset(pdf, 0, sizeof *pdf);
    pdf->width  = width;
    pdf->height = height;
    // Se pasa de unidades de la hoja a puntos y se invierte el eje Y (en PDF crece hacia arriba)
    Append(pdf, "%.4f 0 0 %.4f 0 %.3f cm\n", PT_PER_UNIT, -PT_PER_UNIT, height * PT_PER_UNIT);
    Append(pdf, "1 J 1 j\n");   // extremos y esquinas redondeados: las líneas se unen limpias
}

void PdfSetOrigin(PdfWriter *pdf, float x, float y)
{
    if (x != 0.0f || y != 0.0f) Append(pdf, "1 0 0 1 %.3f %.3f cm\n", -x, -y);
}

void PdfFree(PdfWriter *pdf)
{
    free(pdf->data);
    memset(pdf, 0, sizeof *pdf);
}

static void StrokeColor(PdfWriter *pdf, Color c)
{
    Append(pdf, "%.3f %.3f %.3f RG\n", c.r / 255.0f, c.g / 255.0f, c.b / 255.0f);
}

static void FillColor(PdfWriter *pdf, Color c)
{
    Append(pdf, "%.3f %.3f %.3f rg\n", c.r / 255.0f, c.g / 255.0f, c.b / 255.0f);
}

static void Path(PdfWriter *pdf, const Vector2 *points, int count, bool closed)
{
    for (int i = 0; i < count; i++)
        Append(pdf, "%.3f %.3f %c\n", points[i].x, points[i].y, (i == 0) ? 'm' : 'l');
    if (closed) Append(pdf, "h\n");
}

void PdfPolyline(PdfWriter *pdf, const Vector2 *points, int count, bool closed, float thick, Color color)
{
    if (count < 2) return;
    StrokeColor(pdf, color);
    Append(pdf, "%.3f w\n", thick);
    Path(pdf, points, count, closed);
    Append(pdf, "S\n");
}

void PdfDashedLine(PdfWriter *pdf, Vector2 a, Vector2 b, float thick, float dash, float gap, Color color)
{
    StrokeColor(pdf, color);
    Append(pdf, "%.3f w 0 J [%.3f %.3f] 0 d\n", thick, dash, gap);
    Append(pdf, "%.3f %.3f m %.3f %.3f l S\n", a.x, a.y, b.x, b.y);
    Append(pdf, "[] 0 d 1 J\n");
}

void PdfFillPolygon(PdfWriter *pdf, const Vector2 *points, int count, Color color)
{
    if (count < 3) return;
    FillColor(pdf, color);
    Path(pdf, points, count, true);
    Append(pdf, "f\n");
}

static void EllipsePath(PdfWriter *pdf, Vector2 c, float rx, float ry)
{
    float kx = rx * KAPPA, ky = ry * KAPPA;
    Append(pdf, "%.3f %.3f m\n", c.x + rx, c.y);
    Append(pdf, "%.3f %.3f %.3f %.3f %.3f %.3f c\n", c.x + rx, c.y + ky, c.x + kx, c.y + ry, c.x, c.y + ry);
    Append(pdf, "%.3f %.3f %.3f %.3f %.3f %.3f c\n", c.x - kx, c.y + ry, c.x - rx, c.y + ky, c.x - rx, c.y);
    Append(pdf, "%.3f %.3f %.3f %.3f %.3f %.3f c\n", c.x - rx, c.y - ky, c.x - kx, c.y - ry, c.x, c.y - ry);
    Append(pdf, "%.3f %.3f %.3f %.3f %.3f %.3f c\n", c.x + kx, c.y - ry, c.x + rx, c.y - ky, c.x + rx, c.y);
    Append(pdf, "h\n");
}

void PdfFillEllipse(PdfWriter *pdf, Vector2 center, float rx, float ry, Color color)
{
    FillColor(pdf, color);
    EllipsePath(pdf, center, rx, ry);
    Append(pdf, "f\n");
}

void PdfStrokeEllipse(PdfWriter *pdf, Vector2 center, float rx, float ry, float thick, Color color)
{
    StrokeColor(pdf, color);
    Append(pdf, "%.3f w\n", thick);
    EllipsePath(pdf, center, rx, ry);
    Append(pdf, "S\n");
}

// ---------- Texto ----------

// Pasa un carácter Unicode a la codificación de Helvetica en PDF (WinAnsi, como Windows-1252).
// Devuelve 0 si no existe en ella
static int ToWinAnsi(int cp)
{
    if (cp >= 32 && cp < 127) return cp;
    if (cp >= 0xA0 && cp <= 0xFF) return cp;   // tildes, ñ, ç, ü, ¿, ¡, º, ª...
    switch (cp) {
        case 0x20AC: return 0x80;   // €
        case 0x2026: return 0x85;   // …
        case 0x2018: return 0x91;   // ‘
        case 0x2019: return 0x92;   // ’
        case 0x201C: return 0x93;   // “
        case 0x201D: return 0x94;   // ”
        case 0x2022: return 0x95;   // •
        case 0x2013: return 0x96;   // –
        case 0x2014: return 0x97;   // —
        case 0x2212: return '-';    // − (signo menos)
        default:     return 0;
    }
}

// Lee la siguiente letra de un texto UTF-8 (avanza *p)
static int NextCodepoint(const unsigned char **p)
{
    const unsigned char *s = *p;
    int cp, extra;
    if      (s[0] < 0x80)           { cp = s[0];        extra = 0; }
    else if ((s[0] & 0xE0) == 0xC0) { cp = s[0] & 0x1F; extra = 1; }
    else if ((s[0] & 0xF0) == 0xE0) { cp = s[0] & 0x0F; extra = 2; }
    else                            { cp = s[0] & 0x07; extra = 3; }
    s++;
    for (int i = 0; i < extra && (*s & 0xC0) == 0x80; i++) cp = (cp << 6) | (*s++ & 0x3F);
    *p = s;
    return cp;
}

void PdfText(PdfWriter *pdf, const char *text, float x, float y, float size, bool bold, Color color)
{
    // Texto entre paréntesis, con ( ) \ escapados y las letras en WinAnsi (las de fuera, "?")
    char encoded[1024];
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p && n + 5 < sizeof encoded; ) {
        int c = ToWinAnsi(NextCodepoint(&p));
        if (c == 0) c = '?';
        if (c == '(' || c == ')' || c == '\\') encoded[n++] = '\\';
        if (c < 128) encoded[n++] = (char)c;
        else         n += (size_t)snprintf(encoded + n, sizeof encoded - n, "\\%03o", c);
    }
    encoded[n] = '\0';

    // La página tiene el eje Y invertido: el texto se vuelve a invertir para que salga derecho
    FillColor(pdf, color);
    Append(pdf, "BT /%s %.3f Tf 1 0 0 -1 %.3f %.3f Tm (%s) Tj ET\n",
           bold ? "F2" : "F1", size, x, y + size * ASCENT, encoded);
}

// ---------- Archivo ----------

bool PdfSave(const PdfWriter *pdf, const char *path)
{
    if (pdf->failed) return false;
    FILE *f = PlatformFopen(path, "wb");
    if (f == NULL) return false;

    long offsets[7];
    float w = pdf->width * PT_PER_UNIT, h = pdf->height * PT_PER_UNIT;

    fputs("%PDF-1.4\n%\xE2\xE3\xCF\xD3\n", f);   // la 2ª línea indica que hay datos binarios
    offsets[1] = ftell(f);
    fputs("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n", f);
    offsets[2] = ftell(f);
    fputs("2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n", f);
    offsets[3] = ftell(f);
    fprintf(f, "3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.3f %.3f] "
               "/Resources << /Font << /F1 5 0 R /F2 6 0 R >> >> /Contents 4 0 R >>\nendobj\n", w, h);
    offsets[4] = ftell(f);
    fprintf(f, "4 0 obj\n<< /Length %lu >>\nstream\n", (unsigned long)pdf->length);
    fwrite(pdf->data, 1, pdf->length, f);
    fputs("\nendstream\nendobj\n", f);
    offsets[5] = ftell(f);
    fputs("5 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>\nendobj\n", f);
    offsets[6] = ftell(f);
    fputs("6 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>\nendobj\n", f);

    long xref = ftell(f);
    fputs("xref\n0 7\n0000000000 65535 f \n", f);
    for (int i = 1; i <= 6; i++) fprintf(f, "%010ld 00000 n \n", offsets[i]);
    fprintf(f, "trailer\n<< /Size 7 /Root 1 0 R >>\nstartxref\n%ld\n%%%%EOF\n", xref);

    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    return ok;
}
