#include "textinput.h"
#include "raylib.h"

void TextInputBegin(TextInput *t, const char *initial)
{
    if (t->maxLength <= 0 || t->maxLength >= TEXTINPUT_CAPACITY)
        t->maxLength = TEXTINPUT_CAPACITY - 1;

    t->length = 0;
    while (initial[t->length] != '\0' && t->length < t->maxLength) {
        t->buffer[t->length] = initial[t->length];
        t->length++;
    }
    t->buffer[t->length] = '\0';

    t->active    = true;
    t->selectAll = true;
}

void TextInputCancel(TextInput *t)
{
    t->active    = false;
    t->selectAll = false;
}

// Borra todo el contenido
static void Clear(TextInput *t)
{
    t->length    = 0;
    t->buffer[0] = '\0';
    t->selectAll = false;
}

static bool IsAccepted(const TextInput *t, int c)
{
    if (t->digitsOnly) return c >= '0' && c <= '9';
    return c >= 32 && c < 127;   // ASCII imprimible (las tildes llegarán con la fuente definitiva)
}

TextInputResult TextInputUpdate(TextInput *t)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        TextInputCancel(t);
        return TEXTINPUT_CANCELLED;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        t->active    = false;
        t->selectAll = false;
        return TEXTINPUT_CONFIRMED;
    }

    // Retroceso (también al mantenerlo pulsado)
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        if (t->selectAll) {
            Clear(t);
        } else if (t->length > 0) {
            t->buffer[--t->length] = '\0';
        }
    }

    // Caracteres escritos en este fotograma
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
        if (!IsAccepted(t, c)) continue;
        if (t->selectAll) Clear(t);
        if (t->length < t->maxLength) {
            t->buffer[t->length++] = (char)c;
            t->buffer[t->length]   = '\0';
        }
    }

    return TEXTINPUT_NONE;
}
