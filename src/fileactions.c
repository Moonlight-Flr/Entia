// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include "fileactions.h"
#include "export.h"
#include "notice.h"
#include "platform.h"
#include "recent.h"
#include "settings.h"

// Exportar: pregunta dónde (proponiendo el nombre del diagrama) y escribe el archivo.
// 'pngWidth' = 0 para PDF
static void ExportDiagram(const Document *doc, const FileState *file, int pngWidth)
{
    const char *ext = (pngWidth > 0) ? "png" : "pdf";
    char suggested[PLATFORM_PATH_MAX], path[PLATFORM_PATH_MAX];
    FileStateSuggestPath(file, ext, suggested, sizeof suggested);

    bool cropped = SettingsGet()->cropExport;
    bool chosen = (pngWidth > 0)
        ? PlatformSaveDialog("Exportar imagen PNG", "png", "Imagen PNG", suggested, path, sizeof path)
        : PlatformSaveDialog("Exportar a PDF", "pdf", "Documento PDF", suggested, path, sizeof path);
    if (!chosen) return;

    bool ok = (pngWidth > 0) ? ExportPng(doc, path, pngWidth, cropped) : ExportPdf(doc, path, cropped);
    if (!ok) {
        char message[PLATFORM_PATH_MAX + 200];
        snprintf(message, sizeof message,
                 "No se ha podido exportar:\n%s\n\nComprueba que la carpeta existe y que el archivo "
                 "no está abierto en otro programa.", path);
        PlatformShowError(message);
        return;
    }
    const char *name = path;
    for (const char *p = path; *p; p++) if (*p == '/' || *p == '\\') name = p + 1;
    NoticeShow(TOAST_OK, "Exportado: %.250s", name);   // nombres muy largos se cortan
}

void FileActionRun(RibbonItem action, Document *doc, History *history, FileState *file)
{
    switch (action) {
        case RB_SAVE:
        case RB_SAVE_AS:
            if (FileStateSave(file, doc, history, action == RB_SAVE_AS)) {
                RecentAdd(file->path);
                char name[256];
                FileStateName(file, name, sizeof name);
                NoticeShow(TOAST_OK, "Guardado: %.250s.entia", name);
            }
            break;
        case RB_EXPORT_PDF: ExportDiagram(doc, file, 0);                 break;
        case RB_PNG_HD:     ExportDiagram(doc, file, EXPORT_PNG_HD);     break;
        case RB_PNG_FULLHD: ExportDiagram(doc, file, EXPORT_PNG_FULLHD); break;
        case RB_PNG_2K:     ExportDiagram(doc, file, EXPORT_PNG_2K);     break;
        case RB_COPY_IMAGE:
            if (doc->count == 0 && doc->connCount == 0)
                NoticeShow(TOAST_WARNING, "El diagrama está vacío: no hay nada que copiar");
            else if (ExportCopyImage(doc, GetWindowHandle()))
                NoticeShow(TOAST_OK, "Diagrama copiado como imagen: ya se puede pegar (Ctrl+V)");
            else
                NoticeShow(TOAST_WARNING, "No se pudo copiar la imagen (por ahora solo en Windows)");
            break;
        default:
            break;
    }
}
