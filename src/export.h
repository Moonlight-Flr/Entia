#ifndef EXPORT_H
#define EXPORT_H

#include <stdbool.h>
#include "raylib.h"
#include "document.h"

// Exportar el diagrama: sin rejilla, selección ni marcas de edición.
// Dos formas: la hoja entera, o "solo el diagrama" (recortado a lo que hay dibujado, con un
// pequeño margen alrededor)

#define EXPORT_PNG_HD      1280
#define EXPORT_PNG_FULLHD  1920
#define EXPORT_PNG_2K      2560
#define EXPORT_MARGIN_MM   5.0f   // margen alrededor del dibujo al recortar

// Zona con dibujo (más el margen, dentro de la hoja), en unidades del lienzo. false si está vacío
bool ExportContentArea(const Document *doc, Rectangle *area);

// Imagen PNG. Hoja entera: 'size' píxeles de ancho. Recortada: 'size' píxeles en su lado
// más largo. (Si está vacío, siempre la hoja entera.) false si no se pudo crear o escribir
bool ExportPng(const Document *doc, const char *path, int size, bool cropped);

// PDF vectorial de una página: del tamaño de la hoja, o del dibujo si se recorta
bool ExportPdf(const Document *doc, const char *path, bool cropped);

// Copiar el diagrama como imagen al portapapeles (recortado), para pegarlo en Word u otros
// programas: sale a su tamaño real (en cm). false si está vacío o no se pudo
bool ExportCopyImage(const Document *doc, void *window);

#endif
