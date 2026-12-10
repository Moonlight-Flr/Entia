#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "page.h"
#include "shape.h"

// Un diagrama: la hoja y todos sus símbolos
typedef struct {
    PageSize page;
    Shape   *shapes;     // lista dinámica de símbolos (en orden de dibujo)
    int      count;
    int      capacity;
    int      nextId;     // identificador para el próximo símbolo
} Document;

void   DocInit(Document *doc, PageSize page);
void   DocFree(Document *doc);

// Añade un símbolo centrado en 'center'. Devuelve NULL si no hay memoria
Shape *DocAddShape(Document *doc, ShapeType type, Vector2 center);

// Elimina el símbolo de la posición 'index'
void   DocRemoveShapeAt(Document *doc, int index);

// Sustituye todos los símbolos del documento por una copia de 'shapes'.
// Devuelve false si no hay memoria (el documento queda como estaba)
bool   DocSetShapes(Document *doc, const Shape *shapes, int count);

// Posición en la lista del símbolo con ese identificador, o -1 si no existe
int    DocFindById(const Document *doc, int id);

// Símbolo de más arriba bajo el punto (coordenadas del lienzo), o -1 si no hay ninguno
int    DocHitTest(const Document *doc, Vector2 point);

#endif
