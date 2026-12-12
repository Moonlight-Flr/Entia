// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "page.h"
#include "shape.h"
#include "connection.h"

// Un diagrama: la hoja, sus símbolos y las conexiones entre ellos.
// Símbolos y conexiones comparten la numeración de identificadores (nunca se repiten)
typedef struct {
    PageSize    page;
    Shape      *shapes;          // lista dinámica de símbolos (en orden de dibujo)
    int         count;
    int         capacity;
    Connection *conns;           // lista dinámica de conexiones
    int         connCount;
    int         connCapacity;
    int         nextId;          // identificador para el próximo símbolo o conexión
} Document;

void   DocInit(Document *doc, PageSize page);
void   DocFree(Document *doc);

// Cambia el tamaño de hoja. Los símbolos conservan su tamaño; los que quedarían fuera se
// llevan dentro (lo más cerca posible de donde estaban), y lo mismo los dobleces
void   DocSetPage(Document *doc, PageSize page);

// Añade un símbolo centrado en 'center'. Devuelve NULL si no hay memoria
Shape *DocAddShape(Document *doc, ShapeType type, Vector2 center);

// Elimina el símbolo de la posición 'index' (y las conexiones que llegan a él)
void   DocRemoveShapeAt(Document *doc, int index);

// Sustituye todos los símbolos del documento por una copia de 'shapes'.
// Devuelve false si no hay memoria (el documento queda como estaba)
bool   DocSetShapes(Document *doc, const Shape *shapes, int count);

// Posición en la lista del símbolo con ese identificador, o -1 si no existe
int    DocFindById(const Document *doc, int id);

// Símbolo de más arriba bajo el punto (coordenadas del lienzo), o -1 si no hay ninguno
int    DocHitTest(const Document *doc, Vector2 point);


// ---------- Conexiones ----------

// Añade una conexión entre dos símbolos. Devuelve NULL si no hay memoria
Connection *DocAddConnection(Document *doc, int fromId, int toId, ConnKind kind);

void   DocRemoveConnectionAt(Document *doc, int index);
int    DocFindConnectionById(const Document *doc, int id);

// Sustituye todas las conexiones por una copia de 'conns'
bool   DocSetConnections(Document *doc, const Connection *conns, int count);

// Recorrido de una conexión: del borde del origen al borde del destino (pasando por sus
// puntos de doblez). Devuelve el número de puntos, o 0 si falta alguno de los símbolos
int    DocConnectionPath(const Document *doc, const Connection *c, Vector2 out[CONN_PATH_MAX]);

// Posición donde insertar un doblez nuevo si se arrastra la línea desde 'point'
// (según el tramo más cercano entre origen, dobleces y destino)
int    DocConnectionInsertIndex(const Document *doc, const Connection *c, Vector2 point);

// Las dos líneas de una conexión doble, cada una cortada justo en el contorno de los
// símbolos (así ninguna se queda corta ni se mete dentro). Devuelve false si falta algún símbolo
bool   DocConnectionSidePaths(const Document *doc, const Connection *c,
                              Vector2 left[CONN_SIDE_MAX], int *leftCount,
                              Vector2 right[CONN_SIDE_MAX], int *rightCount);

// Extremos de una conexión
#define CONN_END_FROM 0
#define CONN_END_TO   1

// Fija el extremo 'end' en el punto del contorno del símbolo que queda hacia 'mouse'.
// Si el tramo hasta su vecino queda a menos de 'snap' de ser horizontal o vertical, se
// endereza ("imán"). Devuelve false si no se pudo (símbolo inexistente)
bool   DocConnectionSetAnchor(const Document *doc, Connection *c, int end, Vector2 mouse, float snap);

// Punto de control de un extremo (el fijado en el contorno o el centro del símbolo) y su vecino
// (el doblez más cercano o el otro extremo). Sirve para saber si ese tramo está recto
bool   DocConnectionEndControl(const Document *doc, const Connection *c, int end,
                               Vector2 *point, Vector2 *neighbor);

// Vuelve a calcular el extremo automáticamente (hacia el otro símbolo)
void   DocConnectionClearAnchor(Connection *c, int end);

// Imán para un doblez: si queda a menos de 'snap' de la misma x o y que su vecino,
// se alinea con él (el tramo queda perfectamente horizontal o vertical)
void   DocConnectionSnapBend(const Document *doc, Connection *c, int index, float snap);

// Quita los dobleces que sobran: los que están encima de su vecino o en línea recta con
// sus dos vecinos (el dibujo no cambia). Se usa al soltar tras mover dobleces o tramos
void   DocConnectionSimplify(const Document *doc, Connection *c);

// ---------- Mover un tramo en paralelo ----------

// Copia de la conexión con los extremos fijados donde están y un doblez en cada esquina del
// recorrido que se ve: así cada tramo se puede mover por separado. También devuelve ese
// recorrido. Devuelve false si tiene demasiadas esquinas o falta algún símbolo
bool   DocConnectionMaterialize(const Document *doc, const Connection *c, Connection *out,
                                Vector2 path[CONN_PATH_MAX], int *count);

// Desplaza el tramo 'segment' del recorrido 'path' (el de 'base' materializada) una distancia
// 'offset' en perpendicular, sin girarlo. Si el tramo toca un símbolo, su extremo se desliza
// por el contorno. Escribe el resultado en 'out' y devuelve false si no es posible (la línea
// dejaría de tocar el símbolo o un doblez saldría de la hoja)
bool   DocConnectionShiftSegment(const Document *doc, const Connection *base,
                                 const Vector2 *path, int count, int segment, float offset,
                                 Connection *out);

// ---------- Etiquetas de las conexiones ----------

// Reparte la etiqueta en líneas y las coloca en su sitio (centradas en la posición de la
// etiqueta). Con etiqueta vacía queda una línea vacía (sirve para el cursor al escribir).
// Devuelve false si falta alguno de los símbolos
bool   DocConnectionLabelLayout(const Document *doc, const Connection *c, TextLayout *out);

// Caja que ocupa la etiqueta (un poco más amplia que el texto). Si la etiqueta está vacía,
// una caja pequeña en su posición (para poder pulsar al escribir)
Rectangle DocConnectionLabelBounds(const Document *doc, const Connection *c);

// Conexión cuya etiqueta (con texto) está bajo el punto, o -1
int    DocHitTestLabel(const Document *doc, Vector2 point);

// Coloca el centro de la etiqueta en 'center' (queda unida al punto más cercano de la línea)
void   DocConnectionMoveLabel(const Document *doc, Connection *c, Vector2 center);

// Conexión de más arriba a menos de 'tolerance' del punto, o -1 si no hay ninguna
int    DocHitTestConnection(const Document *doc, Vector2 point, float tolerance);

#endif
