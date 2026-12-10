#ifndef DOCFILE_H
#define DOCFILE_H

#include <stdbool.h>
#include "document.h"

// Archivos .entia: el diagrama guardado como texto legible (UTF-8), una línea por elemento.
//
//   ENTIA 1
//   hoja A4
//   simbolo id=1 tipo=entidad x=130 y=170 ancho=140 alto=60 giro=0 letra=14 subrayado=no texto="Cliente"
//   conexion id=3 desde=1 hasta=2 doble=0 flecha=1 ortogonal=0 dobleces="320,120" etiqueta="1..N" ...
//
// Las claves que no se conocen se ignoran (así una versión antigua de Entia puede abrir, en lo
// posible, archivos de una más nueva) y las que faltan toman su valor por defecto.

#define DOCFILE_VERSION 1

// Guarda el documento. Devuelve false si no se pudo escribir el archivo
bool DocFileSave(const Document *doc, const char *path);

// Abre un archivo y, si es correcto, sustituye el documento por su contenido.
// Si hay un error, el documento no cambia y 'error' explica el motivo
bool DocFileLoad(Document *doc, const char *path, char *error, int errorSize);

#endif
