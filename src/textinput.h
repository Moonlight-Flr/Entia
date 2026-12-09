#ifndef TEXTINPUT_H
#define TEXTINPUT_H

#include <stdbool.h>

#define TEXTINPUT_CAPACITY 64

// Campo de texto de una línea (de momento solo caracteres ASCII)
typedef struct {
    char buffer[TEXTINPUT_CAPACITY];
    int  length;
    int  maxLength;    // máximo de caracteres permitidos
    bool digitsOnly;   // true = solo acepta números
    bool active;       // true mientras el usuario está escribiendo
    bool selectAll;    // todo seleccionado: lo primero que se escriba sustituye el texto
} TextInput;

typedef enum {
    TEXTINPUT_NONE,        // sigue escribiendo
    TEXTINPUT_CONFIRMED,   // pulsó Enter
    TEXTINPUT_CANCELLED    // pulsó Esc
} TextInputResult;

// Activa el campo con un texto inicial (queda todo seleccionado)
void            TextInputBegin(TextInput *t, const char *initial);

// Desactiva el campo sin aplicar nada
void            TextInputCancel(TextInput *t);

// Procesa el teclado. Llamar en cada fotograma mientras t->active sea true
TextInputResult TextInputUpdate(TextInput *t);

#endif
