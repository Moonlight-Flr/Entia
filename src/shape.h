#ifndef SHAPE_H
#define SHAPE_H

#include <stdbool.h>
#include "raylib.h"

#define SHAPE_TEXT_MAX 256   // bytes máximos del texto de un símbolo (UTF-8)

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

// ¿El punto (coordenadas del lienzo) está dentro de la forma del símbolo?
bool        ShapeHitTest(const Shape *s, Vector2 point);

// Dibuja solo la forma (sin texto): sirve para el lienzo y para los iconos del panel
void        ShapeDrawGeometry(ShapeType type, Rectangle bounds, float rotation,
                              float lineWidth, Color fill, Color stroke);

// Dibuja el símbolo completo: forma + texto (+ subrayado)
void        ShapeDraw(const Shape *s);

#endif
