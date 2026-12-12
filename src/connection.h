// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdbool.h>
#include "raylib.h"

#define CONN_MAX_POINTS   16                      // puntos de doblez como máximo
#define CONN_PATH_MAX     (2 * CONN_MAX_POINTS + 4)   // recorrido completo: extremos, dobleces y codos
#define CONN_LABEL_MAX    64                      // bytes de la etiqueta (UTF-8)
#define CONN_DOUBLE_GAP   2.5f                    // separación de cada línea al centro (línea doble)
#define CONN_SIDE_MAX     (2 * CONN_PATH_MAX)     // cada línea de la doble puede tener esquinas en bisel
#define CONN_LABEL_FONT   13.0f                   // tamaño de letra de una etiqueta nueva
#define CONN_LABEL_GAP     4.0f                   // separación de la etiqueta automática a la línea

// Tipos de conexión que ofrece el panel
typedef enum {
    CONN_KIND_LINE,      // línea simple
    CONN_KIND_DOUBLE,    // línea doble: participación total
    CONN_KIND_ARROW,     // flecha (apunta al segundo símbolo): cardinalidad "a uno"
    CONN_KIND_COUNT
} ConnKind;

// Una conexión entre dos símbolos (se guardan por su identificador)
typedef struct {
    int     id;
    int     fromId;                    // símbolo de origen
    int     toId;                      // símbolo de destino (la flecha apunta aquí)
    bool    doubleLine;
    bool    arrow;
    bool    orthogonal;                // recorrido solo horizontal/vertical (paso 12b)
    int     pointCount;                // puntos de doblez (paso 12b)
    Vector2 points[CONN_MAX_POINTS];
    // Extremos fijados a mano en el contorno (paso 12b2). Se guardan en coordenadas propias
    // del símbolo (-1..1, sin girar), así siguen pegados aunque el símbolo se mueva o cambie
    // de tamaño. Sin fijar, el extremo se calcula solo (hacia el otro símbolo)
    bool    fromAnchored;
    bool    toAnchored;
    Vector2 fromAnchor;
    Vector2 toAnchor;
    char    label[CONN_LABEL_MAX];     // etiqueta: cardinalidad, rol, "disjunta"... (paso 12c)
    float   labelSize;                 // tamaño de letra de la etiqueta
    // Posición de la etiqueta. Sin colocar: en el centro de la línea, a un lado.
    // Colocada a mano: en el punto que está a 'labelT' (0..1) del recorrido, más 'labelOffset';
    // así sigue a la línea cuando se mueven los símbolos
    bool    labelPlaced;
    float   labelT;
    Vector2 labelOffset;
} Connection;

const char *ConnKindName(ConnKind kind);

void  ConnectionInit(Connection *c, int id, int fromId, int toId, ConnKind kind);

// Dibuja una polilínea simple (tramos unidos)
void  ConnectionDrawLines(const Vector2 *points, int count, float lineWidth, Color color);

// Punta de flecha abierta (en forma de "V") en 'tip', apuntando en la dirección prev -> tip
void  ConnectionDrawArrowHead(Vector2 prev, Vector2 tip, float lineWidth, Color color);

// Línea doble con flecha: recorta el final de una de las dos líneas justo donde toca un lado
// de la punta (así la doble no atraviesa la flecha). 'prev' y 'tip' son los dos últimos
// puntos del recorrido central; 'side' es una de las dos líneas
void  ConnectionClipToArrow(Vector2 prev, Vector2 tip, Vector2 *side, int count);

// Dibuja un recorrido con el estilo indicado, de forma aproximada (sin ajustar la línea doble
// al contorno de los símbolos). Sirve para la vista previa y los iconos del panel

void  ConnectionDrawPath(const Vector2 *points, int count, bool doubleLine, bool arrow,
                         float lineWidth, Color color);

// Icono del tipo de conexión para el panel
void  ConnKindDrawIcon(ConnKind kind, Rectangle area, Color color);

// Añade un punto de doblez en la posición 'index' (0 = el más cercano al origen).
// Devuelve false si ya hay el máximo de puntos
bool  ConnectionInsertPoint(Connection *c, int index, Vector2 p);

// Quita el punto de doblez 'index'
void  ConnectionRemovePoint(Connection *c, int index);

// Distancia de un punto al recorrido (al tramo más cercano)
float PathDistance(const Vector2 *points, int count, Vector2 p);

#endif
