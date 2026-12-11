#ifndef TABSTRIP_H
#define TABSTRIP_H

#include <stdbool.h>
#include "raylib.h"
#include "doctabs.h"

// Fila de pestañas de documentos, encima del lienzo: una por diagrama abierto (nombre en
// rojo con * si tiene cambios sin guardar, en verde si está guardado), con su X para
// cerrarla, y un botón + para abrir otra (desactivado con DOC_TABS_MAX abiertas)

typedef enum { TABSTRIP_NONE, TABSTRIP_ACTIVATE, TABSTRIP_CLOSE, TABSTRIP_NEW } TabStripKind;

typedef struct {
    TabStripKind kind;
    int          index;   // pestaña (para ACTIVATE y CLOSE)
} TabStripAction;

typedef struct {
    Rectangle tabs[DOC_TABS_MAX];
    Rectangle close[DOC_TABS_MAX];   // X de cada pestaña
    Rectangle plus;
    int       count;
    int       hover;        // pestaña bajo el ratón (-1: ninguna; DOC_TABS_MAX: el +)
    double    hoverStart;   // desde cuándo (para la ayuda)
} TabStrip;

void           TabStripInit(TabStrip *s);

// Calcula las zonas y atiende los clics (izquierdo: activar o cerrar con la X; central: cerrar)
TabStripAction TabStripUpdate(TabStrip *s, Rectangle area, const DocTabs *tabs);

void           TabStripDraw(const TabStrip *s, const DocTabs *tabs);

// Ayuda al dejar el ratón encima: la ruta completa del diagrama, o qué hace el +
void           TabStripDrawTooltip(const TabStrip *s, const DocTabs *tabs);

#endif
