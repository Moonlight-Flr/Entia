#include <stdio.h>
#include "export.h"
#include "canvas.h"
#include "gfx.h"
#include "pdf.h"
#include "platform.h"

#define SUPERSAMPLE 2   // se dibuja al doble de tamaño y se reduce: bordes suaves

bool ExportPng(const Document *doc, const char *path, int width)
{
    Vector2 page = PageGetSize(doc->page);
    int height = (int)(width * page.y / page.x + 0.5f);
    int bigW = width * SUPERSAMPLE, bigH = height * SUPERSAMPLE;

    // 1) Se dibuja la hoja en una imagen fuera de la pantalla
    RenderTexture2D target = LoadRenderTexture(bigW, bigH);
    if (target.id == 0) return false;

    Camera2D camera = { 0 };
    camera.zoom = (float)bigW / page.x;   // la hoja ocupa toda la imagen
    BeginTextureMode(target);
        ClearBackground(WHITE);
        BeginMode2D(camera);
            CanvasDrawDiagram(doc);
        EndMode2D();
    EndTextureMode();

    // 2) Se pasa a una imagen normal: vuelta vertical (OpenGL la guarda al revés), sin canal
    //    de transparencia (si no, los bordes suaves del texto quedarían semitransparentes)
    //    y reducida a su tamaño final
    Image image = LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    if (image.data == NULL) return false;
    ImageFlipVertical(&image);
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    ImageResize(&image, width, height);

    // 3) Se codifica en PNG y se escribe (con PlatformFopen, por las rutas con tildes)
    int size = 0;
    unsigned char *png = ExportImageToMemory(image, ".png", &size);
    UnloadImage(image);
    if (png == NULL || size <= 0) return false;

    FILE *f = PlatformFopen(path, "wb");
    bool ok = (f != NULL) && fwrite(png, 1, (size_t)size, f) == (size_t)size;
    if (f != NULL && fclose(f) != 0) ok = false;
    MemFree(png);
    return ok;
}

bool ExportPdf(const Document *doc, const char *path)
{
    Vector2   page = PageGetSize(doc->page);
    PdfWriter pdf;
    PdfBegin(&pdf, page.x, page.y);

    GfxSetPdfTarget(&pdf);   // todo lo que se dibuje ahora va al PDF
    CanvasDrawDiagram(doc);
    GfxSetPdfTarget(NULL);

    bool ok = PdfSave(&pdf, path);
    PdfFree(&pdf);
    return ok;
}
