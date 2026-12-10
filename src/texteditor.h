#ifndef TEXTEDITOR_H
#define TEXTEDITOR_H

#include <stdbool.h>
#include "raylib.h"
#include "canvas.h"
#include "document.h"

// Edición de texto directamente sobre el lienzo: el de un símbolo o la etiqueta de una
// conexión (símbolos y conexiones comparten la numeración, así que basta con el identificador)
typedef struct {
    bool active;                       // ¿se está escribiendo?
    int  targetId;                     // símbolo o conexión que se edita
    int  caret;                        // posición del cursor de texto (en bytes, UTF-8)
    int  anchor;                       // otro extremo de la selección (= caret: nada seleccionado)
    bool dragging;                     // seleccionando con el ratón (botón pulsado)
    int  clickCount;                   // clics seguidos: 1 cursor, 2 palabra, 3 todo
    double  lastClickTime;
    Vector2 lastClickPos;              // en pantalla (para saber si es el mismo sitio)
    char original[SHAPE_TEXT_MAX];     // texto antes de editar (para poder cancelar con Esc)
} TextEditor;

void TextEditorInit(TextEditor *e);

// Empieza a editar el símbolo o la etiqueta de la conexión. Devuelve false si no admite texto
bool TextEditorBegin(TextEditor *e, Document *doc, int targetId);

// Termina conservando los cambios (quita los espacios y saltos de línea sobrantes
// al principio y al final del texto)
void TextEditorCommit(TextEditor *e, Document *doc);

// Termina descartando los cambios (vuelve el texto original)
void TextEditorCancel(TextEditor *e, Document *doc);

// Procesa el teclado. Llamar en cada fotograma mientras e->active sea true
void TextEditorUpdate(TextEditor *e, Document *doc);

// Clic dentro del texto que se edita (coordenadas del lienzo):
//   1 clic: coloca el cursor (con Mayús, amplía la selección hasta ahí)
//   2 clics seguidos: selecciona la palabra · 3 clics: selecciona todo el texto
void TextEditorClickAt(TextEditor *e, const Document *doc, Vector2 world);

// Mientras se mantiene pulsado el botón tras un clic, arrastrar selecciona el texto.
// Llamar en cada fotograma mientras e->active sea true
void TextEditorMouseUpdate(TextEditor *e, const Document *doc, Vector2 world);

// ¿El punto (coordenadas del lienzo) está sobre el símbolo o la etiqueta que se edita?
bool TextEditorIsOverShape(const TextEditor *e, const Document *doc, Vector2 world);

// Dibuja el cursor de texto y el resaltado del texto seleccionado
void TextEditorDraw(const TextEditor *e, const Document *doc, Rectangle canvas,
                    const CanvasView *view);

#endif
