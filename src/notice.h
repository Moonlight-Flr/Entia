// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef NOTICE_H
#define NOTICE_H

#include <stdbool.h>
#include "raylib.h"
#include "ui.h"

// Aviso temporal ("Guardado: ...", "Máximo 8 pestañas...") que aparece sobre el lienzo y se
// desvanece solo. Mientras se ve, la barra de estado muestra también su texto

void        NoticeShow(ToastKind kind, const char *format, ...);
bool        NoticeVisible(void);
const char *NoticeText(void);
void        NoticeDraw(Rectangle canvas);   // aparece y se va suavemente

// Para el reposo (idle.h): ¿se está moviendo ahora (apareciendo o yéndose)? Si no, cuánto
// falta para que empiece a irse (o un número grande si no hay aviso)
bool        NoticeAnimating(void);
double      NoticeSecondsToChange(void);

#endif
