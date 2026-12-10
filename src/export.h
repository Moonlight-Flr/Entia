#ifndef EXPORT_H
#define EXPORT_H

#include <stdbool.h>
#include "document.h"

// Exportar el diagrama: solo la hoja (sin rejilla, selección ni marcas de edición)

// Anchos de las imágenes PNG (el alto sale proporcional a la hoja)
#define EXPORT_PNG_HD      1280
#define EXPORT_PNG_FULLHD  1920
#define EXPORT_PNG_2K      2560

// Imagen PNG de 'width' píxeles de ancho. Devuelve false si no se pudo crear o escribir
bool ExportPng(const Document *doc, const char *path, int width);

// PDF vectorial de una página, del tamaño de la hoja
bool ExportPdf(const Document *doc, const char *path);

#endif
