// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef SHAPE_H
#define SHAPE_H

#include <stdbool.h>
#include "raylib.h"
#include "textlayout.h"

#define SHAPE_TEXT_MAX 256   // bytes máximos del texto de un símbolo (UTF-8)
#define SHAPE_MIN_FONT   6.0f   // tamaño de letra mínimo al encoger un símbolo

// Tipos de símbolo de la notación E-R (Silberschatz)
typedef enum {
    SHAPE_ENTITY,              // rectángulo
    SHAPE_WEAK_ENTITY,         // rectángulo doble
    SHAPE_RELATION,            // rombo
    SHAPE_IDENT_RELATION,      // rombo doble
    SHAPE_ATTRIBUTE,           // elipse
    SHAPE_MULTIVALUED,         // elipse doble
    SHAPE_DERIVED,             // elipse discontinua
    SHAPE_SPECIALIZATION,      // triángulo "ES"
    SHAPE_TYPE_COUNT
} ShapeType;

// Subrayado del texto de un atributo
typedef enum {
    UNDERLINE_NONE,
    UNDERLINE_SOLID,    // clave primaria
    UNDERLINE_DASHED    // discriminador de entidad débil
} Underline;

// Un símbolo colocado en el diagrama (coordenadas del lienzo)
typedef struct {
    int       id;
    ShapeType type;
    Rectangle bounds;      // caja que contiene el símbolo
    float     rotation;    // grados (solo se usa en el triángulo ES)
    float     fontSize;
    Underline underline;
    char      text[SHAPE_TEXT_MAX];
} Shape;

// Nombre del tipo para mostrar en el panel
const char *ShapeTypeName(ShapeType type);

// Tamaño con el que se crea cada tipo
Vector2     ShapeDefaultSize(ShapeType type);

// Prepara un símbolo nuevo centrado en 'center'
void        ShapeInit(Shape *s, int id, ShapeType type, Vector2 center);

// Caja que ocupa realmente el símbolo en la hoja (tiene en cuenta la rotación)
Rectangle   ShapeVisualBounds(const Shape *s);

// Punto del contorno del símbolo en la dirección de 'toward' (desde su centro).
// Es donde empieza o termina una conexión, para que la línea no se meta dentro del símbolo
Vector2     ShapeBoundaryPoint(const Shape *s, Vector2 toward);

// Conversión entre el lienzo y las coordenadas propias del símbolo: (0,0) es el centro y
// ±1 los bordes de su caja, sin girar. Sirve para fijar puntos que acompañan al símbolo
Vector2     ShapeWorldToLocal(const Shape *s, Vector2 world);
Vector2     ShapeLocalToWorld(const Shape *s, Vector2 local);

// Punto del contorno más cercano a 'p' (sirve para deslizar un extremo por el borde)
Vector2     ShapeNearestBoundaryPoint(const Shape *s, Vector2 p);

// ¿El punto (coordenadas del lienzo) está dentro de la forma del símbolo?
bool        ShapeHitTest(const Shape *s, Vector2 point);

// ¿Se puede escribir en este símbolo? (hoy, todos: el triángulo empieza con "ES")
bool        ShapeHasEditableText(const Shape *s);

// Reparte el texto del símbolo en líneas y las coloca centradas. Si no cabe con su
// tamaño de letra, se usa uno más pequeño (como mínimo SHAPE_MIN_FONT)
void        ShapeLayoutText(const Shape *s, TextLayout *out);

// ¿Cabría el texto del símbolo en la caja 'bounds'? Sirve para impedir encoger el símbolo
// más de la cuenta. Con "Reducir letra al encoger" activado se comprueba con la letra mínima
// (la letra se reduce); si no, con su propio tamaño de letra (el símbolo deja de encoger antes)
bool        ShapeTextFits(const Shape *s, Rectangle bounds);

// Agranda el símbolo (manteniendo su proporción y su centro) hasta que su texto quepa
// con su tamaño de letra, sin salirse de la hoja
void        ShapeGrowToFitText(Shape *s, Vector2 pageSize);

// Dibuja solo la forma (sin texto): sirve para el lienzo y para los iconos del panel
void        ShapeDrawGeometry(ShapeType type, Rectangle bounds, float rotation,
                              float lineWidth, Color fill, Color stroke);

// Dibuja el símbolo completo: forma + texto (+ subrayado)
void        ShapeDraw(const Shape *s);

#endif
