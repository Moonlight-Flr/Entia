// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <stdlib.h>
#include "export.h"
#include "canvas.h"
#include "gfx.h"
#include "pdf.h"
#include "platform.h"

#define SUPERSAMPLE     2      // se dibuja al doble de tamaño y se reduce: bordes suaves
#define SCAN_SCALE      1.5f   // resolución para buscar dónde hay dibujo (píxeles por unidad)
#define COPY_PX_PER_MM  10.0f  // imagen copiada: 10 píxeles por mm (254 ppp, nítida al imprimir)
#define MAX_SIDE        4096   // ningún lado de una imagen más grande que esto

// (Las medidas del diagrama van en unidades del lienzo: 96 por pulgada; ver page.h)

// Dibuja la zona 'region' (unidades) del diagrama en una imagen de outW x outH píxeles (RGB, sin
// transparencia: si no, los bordes suaves del texto quedarían semitransparentes)
static Image RenderRegion(const Document *doc, Rectangle region, int outW, int outH, int supersample)
{
    Image none = { 0 };
    int bigW = outW * supersample, bigH = outH * supersample;
    RenderTexture2D target = LoadRenderTexture(bigW, bigH);
    if (target.id == 0) return none;

    Camera2D camera = { 0 };
    camera.target = (Vector2){ region.x, region.y };   // esa esquina, arriba a la izquierda
    camera.zoom   = (float)bigW / region.width;
    BeginTextureMode(target);
        ClearBackground(WHITE);
        BeginMode2D(camera);
            CanvasDrawDiagram(doc);
        EndMode2D();
    EndTextureMode();

    Image image = LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    if (image.data == NULL) return none;
    ImageFlipVertical(&image);   // (OpenGL la guarda al revés)
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    if (supersample > 1) ImageResize(&image, outW, outH);
    return image;
}

// Zona con dibujo (más el margen, dentro de la hoja), en unidades del lienzo. false si está vacío
static bool ExportContentArea(const Document *doc, Rectangle *area)
{
    if (doc->count == 0 && doc->connCount == 0) return false;

    // Se dibuja la hoja y se busca qué parte no es blanca: así entra todo (etiquetas, puntas
    // de flecha, letra que sobresale...) sin tener que calcular la forma de cada cosa
    Vector2 page  = PageGetSize(doc->page);
    float   scale = SCAN_SCALE;
    if (page.x * scale > MAX_SIDE) scale = MAX_SIDE / page.x;
    int   w = (int)(page.x * scale), h = (int)(page.y * scale);
    Image image = RenderRegion(doc, (Rectangle){ 0, 0, page.x, page.y }, w, h, 1);
    if (image.data == NULL) return false;

    const unsigned char *px = image.data;
    int minX = w, minY = h, maxX = -1, maxY = -1;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const unsigned char *p = px + ((size_t)y * w + x) * 3;
            if (p[0] < 245 || p[1] < 245 || p[2] < 245) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        }
    UnloadImage(image);
    if (maxX < 0) return false;   // nada dibujado

    float margin = PageMmToUnits(EXPORT_MARGIN_MM);
    float x0 = minX / scale - margin, y0 = minY / scale - margin;
    float x1 = (maxX + 1) / scale + margin, y1 = (maxY + 1) / scale + margin;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > page.x) x1 = page.x;
    if (y1 > page.y) y1 = page.y;
    *area = (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
    return true;
}

// Zona a exportar: la hoja entera, o el dibujo si se recorta (y no está vacío)
static Rectangle ExportArea(const Document *doc, bool cropped)
{
    Vector2   page = PageGetSize(doc->page);
    Rectangle area = { 0, 0, page.x, page.y };
    if (cropped) ExportContentArea(doc, &area);
    return area;
}

bool ExportPng(const Document *doc, const char *path, int size, bool cropped)
{
    Rectangle area = ExportArea(doc, cropped);
    int width, height;
    if (cropped && area.height > area.width) {   // recortada: el lado más largo mide 'size'
        height = size;
        width  = (int)(size * area.width / area.height + 0.5f);
    } else {
        width  = size;
        height = (int)(size * area.height / area.width + 0.5f);
    }
    if (width < 1) width = 1;
    if (height < 1) height = 1;

    Image image = RenderRegion(doc, area, width, height, SUPERSAMPLE);
    if (image.data == NULL) return false;

    // Se codifica en PNG y se escribe (con PlatformFopen, por las rutas con tildes)
    int sizeBytes = 0;
    unsigned char *png = ExportImageToMemory(image, ".png", &sizeBytes);
    UnloadImage(image);
    if (png == NULL || sizeBytes <= 0) return false;

    FILE *f = PlatformFopen(path, "wb");
    bool ok = (f != NULL) && fwrite(png, 1, (size_t)sizeBytes, f) == (size_t)sizeBytes;
    if (f != NULL && fclose(f) != 0) ok = false;
    MemFree(png);
    return ok;
}

bool ExportPdf(const Document *doc, const char *path, bool cropped)
{
    Rectangle area = ExportArea(doc, cropped);
    PdfWriter pdf;
    PdfBegin(&pdf, area.width, area.height);
    PdfSetOrigin(&pdf, area.x, area.y);   // esa esquina del diagrama, arriba a la izquierda

    GfxSetPdfTarget(&pdf);   // todo lo que se dibuje ahora va al PDF
    CanvasDrawDiagram(doc);
    GfxSetPdfTarget(NULL);

    bool ok = PdfSave(&pdf, path);
    PdfFree(&pdf);
    return ok;
}

bool ExportCopyImage(const Document *doc, void *window)
{
    Rectangle area;
    if (!ExportContentArea(doc, &area)) return false;
    float scale = COPY_PX_PER_MM / PAGE_UNITS_PER_MM;   // píxeles por unidad
    if (area.width * scale > MAX_SIDE)  scale = MAX_SIDE / area.width;
    if (area.height * scale > MAX_SIDE) scale = MAX_SIDE / area.height;
    int w = (int)(area.width * scale + 0.5f), h = (int)(area.height * scale + 0.5f);
    if (w < 1 || h < 1) return false;

    Image image = RenderRegion(doc, area, w, h, SUPERSAMPLE);
    if (image.data == NULL) return false;
    // (píxeles por metro: para que, al pegarla, salga a su tamaño real)
    int  ppm = (int)(scale * PAGE_UNITS_PER_MM * 1000.0f + 0.5f);   // píxeles por metro
    bool ok  = PlatformCopyImage(image.data, image.width, image.height, ppm, window);
    UnloadImage(image);
    return ok;
}
