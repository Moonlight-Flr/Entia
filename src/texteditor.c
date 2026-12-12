// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stddef.h>
#include <string.h>
#include "texteditor.h"
#include "theme.h"
#include "uiscale.h"

#define MULTI_CLICK_TIME   0.4     // segundos entre clics para que cuenten como doble/triple
#define MULTI_CLICK_DIST   5.0f    // píxeles de pantalla de margen entre esos clics

// ---------- Texto que se edita ----------

static Shape *EditedShape(const TextEditor *e, const Document *doc)
{
    int index = DocFindById(doc, e->targetId);
    return (index >= 0) ? &doc->shapes[index] : NULL;
}

static Connection *EditedConnection(const TextEditor *e, const Document *doc)
{
    int index = DocFindConnectionById(doc, e->targetId);
    return (index >= 0) ? &doc->conns[index] : NULL;
}

// Texto que se edita y su tamaño máximo en bytes (NULL si ya no existe)
static char *EditedText(const TextEditor *e, const Document *doc, int *capacity)
{
    Shape *s = EditedShape(e, doc);
    if (s != NULL) { *capacity = SHAPE_TEXT_MAX; return s->text; }
    Connection *c = EditedConnection(e, doc);
    if (c != NULL) { *capacity = CONN_LABEL_MAX; return c->label; }
    return NULL;
}

// Reparto en líneas del texto que se edita, ya colocado en el lienzo
static bool EditedLayout(const TextEditor *e, const Document *doc, TextLayout *layout)
{
    const Shape *s = EditedShape(e, doc);
    if (s != NULL) { ShapeLayoutText(s, layout); return true; }
    const Connection *c = EditedConnection(e, doc);
    return c != NULL && DocConnectionLabelLayout(doc, c, layout);
}

// ---------- UTF-8 y palabras ----------

// En UTF-8 una letra puede ocupar varios bytes: los de continuación son 10xxxxxx
static bool IsContinuationByte(char c)
{
    return ((unsigned char)c & 0xC0) == 0x80;
}

static int PrevCharStart(const char *text, int pos)
{
    if (pos <= 0) return 0;
    pos--;
    while (pos > 0 && IsContinuationByte(text[pos])) pos--;
    return pos;
}

static int NextCharStart(const char *text, int pos)
{
    int n = (int)strlen(text);
    if (pos >= n) return n;
    pos++;
    while (pos < n && IsContinuationByte(text[pos])) pos++;
    return pos;
}

// Las palabras se separan por espacios y saltos de línea ("0..N" cuenta como una palabra)
static bool IsSeparator(char c) { return c == ' ' || c == '\n'; }

// Palabra (o grupo de espacios) que contiene la posición 'pos': [*from, *to)
static void WordAt(const char *text, int pos, int *from, int *to)
{
    int n = (int)strlen(text);
    if (n == 0) { *from = *to = 0; return; }
    if (pos >= n) pos = PrevCharStart(text, n);   // clic tras el final: la última palabra

    // Si se pulsa justo al final de una palabra (antes de un espacio), cuenta esa palabra
    if (pos > 0 && IsSeparator(text[pos]) && !IsSeparator(text[pos - 1])) pos = PrevCharStart(text, pos);

    if (text[pos] == '\n') { *from = pos; *to = pos + 1; return; }   // salto de línea suelto

    bool sep = IsSeparator(text[pos]);
    int  a = pos, b = pos;
    while (a > 0 && text[a - 1] != '\n' && IsSeparator(text[a - 1]) == sep) a--;
    while (b < n && text[b] != '\n' && IsSeparator(text[b]) == sep) b++;
    *from = a;
    *to   = b;
}

// Inicio de la palabra anterior / final de la siguiente (Ctrl+flechas)
static int PrevWordStart(const char *text, int pos)
{
    while (pos > 0 && IsSeparator(text[pos - 1])) pos--;
    while (pos > 0 && !IsSeparator(text[pos - 1])) pos--;
    return pos;
}

static int NextWordEnd(const char *text, int pos)
{
    int n = (int)strlen(text);
    while (pos < n && IsSeparator(text[pos])) pos++;
    while (pos < n && !IsSeparator(text[pos])) pos++;
    return pos;
}

// ---------- Selección ----------

static bool HasSelection(const TextEditor *e) { return e->anchor != e->caret; }
static int  SelFrom(const TextEditor *e)      { return (e->anchor < e->caret) ? e->anchor : e->caret; }
static int  SelTo(const TextEditor *e)        { return (e->anchor > e->caret) ? e->anchor : e->caret; }

// Coloca el cursor; si 'extend' es false, además se quita la selección
static void MoveCaret(TextEditor *e, int pos, bool extend)
{
    e->caret = pos;
    if (!extend) e->anchor = pos;
}

// Borra los bytes [from, to)
static void EraseRange(char *text, int from, int to)
{
    int n = (int)strlen(text);
    memmove(text + from, text + to, (size_t)(n - to + 1));   // +1: incluye el '\0'
}

// Borra el texto seleccionado (si lo hay). Devuelve true si se borró algo
static bool DeleteSelection(TextEditor *e, char *text)
{
    if (!HasSelection(e)) return false;
    int from = SelFrom(e);
    EraseRange(text, from, SelTo(e));
    MoveCaret(e, from, false);
    return true;
}

// Inserta 'bytes' en la posición del cursor (si cabe)
static bool InsertAtCaret(TextEditor *e, char *text, int capacity, const char *bytes, int size)
{
    int n = (int)strlen(text);
    if (n + size >= capacity) return false;
    memmove(text + e->caret + size, text + e->caret, (size_t)(n - e->caret + 1));
    memcpy(text + e->caret, bytes, (size_t)size);
    MoveCaret(e, e->caret + size, false);
    return true;
}

// Copia el texto seleccionado al portapapeles del sistema
static void CopySelection(const TextEditor *e, const char *text)
{
    if (!HasSelection(e)) return;
    char buffer[SHAPE_TEXT_MAX];
    int  size = SelTo(e) - SelFrom(e);
    memcpy(buffer, text + SelFrom(e), (size_t)size);
    buffer[size] = '\0';
    SetClipboardText(buffer);
}

// Pega el texto del portapapeles (sin caracteres de control, salvo los saltos de línea).
// Se pega letra a letra, así nunca se corta una letra a medias si no cabe todo
static void PasteClipboard(TextEditor *e, char *text, int capacity)
{
    const char *clip = GetClipboardText();
    if (clip == NULL) return;

    for (int i = 0; clip[i] != '\0'; ) {
        int  start = i;
        char c     = clip[start];
        i = NextCharStart(clip, i);
        if (c == '\r') continue;
        if (c == '\t') c = ' ';
        if ((unsigned char)c < 32 && c != '\n') continue;

        bool ok = (i - start == 1) ? InsertAtCaret(e, text, capacity, &c, 1)
                                   : InsertAtCaret(e, text, capacity, clip + start, i - start);
        if (!ok) break;
    }
}

// ---------- Posiciones en el lienzo ----------

static float AbsF(float v) { return (v < 0.0f) ? -v : v; }

// Línea en la que está una posición del texto
static int LineOf(const TextLayout *layout, int pos)
{
    int line = 0;
    for (int i = 0; i < layout->count; i++)
        if (layout->lines[i].start <= pos) line = i;
    return line;
}

// Coordenada x (lienzo) de una posición del texto dentro de su línea. Se mide desde el inicio
// de la línea; así también cuentan los espacios escritos al final, que el reparto no incluye
static float XOf(const char *text, const TextLayout *layout, int line, int pos)
{
    const TextLine *l = &layout->lines[line];
    return l->x + TextMeasureRange(text, l->start, pos - l->start, layout->fontSize, layout->bold);
}

// Posición del texto (en bytes) más cercana a la coordenada x dentro de la línea indicada
static int PosFromX(const char *text, const TextLayout *layout, int line, float x)
{
    const TextLine *l    = &layout->lines[line];
    int             end  = l->start + l->length;
    int             best = l->start;
    float           bestDistance = AbsF(x - l->x);

    for (int pos = l->start; pos < end; ) {
        pos = NextCharStart(text, pos);
        if (pos > end) pos = end;
        float edge = XOf(text, layout, line, pos);
        if (AbsF(x - edge) < bestDistance) {
            bestDistance = AbsF(x - edge);
            best = pos;
        }
    }
    return best;
}

// Posición del texto bajo un punto del lienzo
// (por encima o por debajo del texto cuentan la primera o la última línea)
static int PosFromPoint(const char *text, const TextLayout *layout, Vector2 world)
{
    if (layout->count == 0) return 0;
    int line = (world.y < layout->lines[0].y) ? 0
             : (int)((world.y - layout->lines[0].y) / layout->lineHeight);
    if (line >= layout->count) line = layout->count - 1;
    return PosFromX(text, layout, line, world.x);
}

static bool KeyPressedOrRepeat(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

// ---------- Funciones públicas ----------

void TextEditorInit(TextEditor *e)
{
    memset(e, 0, sizeof *e);
    e->targetId      = -1;
    e->lastClickTime = -1.0;
}

bool TextEditorBegin(TextEditor *e, Document *doc, int targetId)
{
    int index = DocFindById(doc, targetId);
    if (index >= 0 && !ShapeHasEditableText(&doc->shapes[index])) return false;

    e->targetId = targetId;
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text == NULL) return false;

    memcpy(e->original, text, (size_t)capacity);
    e->active     = true;
    e->anchor     = 0;                       // al empezar, todo seleccionado:
    e->caret      = (int)strlen(text);       // escribir sustituye el texto
    e->dragging   = false;
    e->clickCount = 0;
    return true;
}

// Quita espacios y saltos de línea al principio y al final
static void TrimText(char *text)
{
    int n = (int)strlen(text);
    while (n > 0 && (text[n - 1] == ' ' || text[n - 1] == '\n')) text[--n] = '\0';

    int start = 0;
    while (text[start] == ' ' || text[start] == '\n') start++;
    if (start > 0) memmove(text, text + start, (size_t)(n - start + 1));
}

static void Finish(TextEditor *e)
{
    e->active   = false;
    e->dragging = false;
    e->anchor   = e->caret = 0;
}

void TextEditorCommit(TextEditor *e, Document *doc)
{
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text != NULL) TrimText(text);
    Finish(e);
}

// Termina descartando los cambios (vuelve el texto original)
static void TextEditorCancel(TextEditor *e, Document *doc)
{
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text != NULL) memcpy(text, e->original, (size_t)capacity);
    Finish(e);
}

void TextEditorUpdate(TextEditor *e, Document *doc)
{
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text == NULL) { Finish(e); return; }

    bool ctrl    = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift   = IsKeyDown(KEY_LEFT_SHIFT)   || IsKeyDown(KEY_RIGHT_SHIFT);
    bool changed = false;

    // Terminar: Esc descarta, Enter conserva (Mayús+Enter añade una línea)
    if (IsKeyPressed(KEY_ESCAPE)) { TextEditorCancel(e, doc); return; }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        if (!shift) { TextEditorCommit(e, doc); return; }
        DeleteSelection(e, text);
        InsertAtCaret(e, text, capacity, "\n", 1);
        changed = true;
    }

    // Ctrl+A: todo · Ctrl+C: copiar · Ctrl+X: cortar · Ctrl+V: pegar
    int n = (int)strlen(text);
    if (ctrl && IsKeyPressed(KEY_A)) { e->anchor = 0; e->caret = n; }
    if (ctrl && IsKeyPressed(KEY_C)) CopySelection(e, text);
    if (ctrl && IsKeyPressed(KEY_X)) { CopySelection(e, text); changed |= DeleteSelection(e, text); }
    if (ctrl && IsKeyPressed(KEY_V)) { DeleteSelection(e, text); PasteClipboard(e, text, capacity); changed = true; }

    // Borrar: si hay selección, se borra lo seleccionado; si no, la letra (con Ctrl, la palabra)
    if (KeyPressedOrRepeat(KEY_BACKSPACE)) {
        if (!DeleteSelection(e, text) && e->caret > 0) {
            int from = ctrl ? PrevWordStart(text, e->caret) : PrevCharStart(text, e->caret);
            EraseRange(text, from, e->caret);
            MoveCaret(e, from, false);
        }
        changed = true;
    }
    if (KeyPressedOrRepeat(KEY_DELETE)) {
        if (!DeleteSelection(e, text)) {
            int to = ctrl ? NextWordEnd(text, e->caret) : NextCharStart(text, e->caret);
            EraseRange(text, e->caret, to);
        }
        changed = true;
    }

    // Mover el cursor de texto. Con Mayús se amplía la selección; con Ctrl, de palabra en palabra.
    // Sin Mayús, si había selección, la flecha lleva al principio o al final de ella
    n = (int)strlen(text);
    if (KeyPressedOrRepeat(KEY_LEFT)) {
        int pos = ctrl ? PrevWordStart(text, e->caret) : PrevCharStart(text, e->caret);
        if (!shift && !ctrl && HasSelection(e)) pos = SelFrom(e);
        MoveCaret(e, pos, shift);
    }
    if (KeyPressedOrRepeat(KEY_RIGHT)) {
        int pos = ctrl ? NextWordEnd(text, e->caret) : NextCharStart(text, e->caret);
        if (!shift && !ctrl && HasSelection(e)) pos = SelTo(e);
        MoveCaret(e, pos, shift);
    }
    if (KeyPressedOrRepeat(KEY_UP) || KeyPressedOrRepeat(KEY_DOWN)) {   // línea anterior / siguiente
        TextLayout layout;
        if (EditedLayout(e, doc, &layout)) {
            int line   = LineOf(&layout, e->caret);
            int target = line + (KeyPressedOrRepeat(KEY_DOWN) ? 1 : -1);
            int pos    = (target < 0) ? 0 : (target >= layout.count) ? n
                       : PosFromX(text, &layout, target, XOf(text, &layout, line, e->caret));
            MoveCaret(e, pos, shift);
        }
    }
    if (IsKeyPressed(KEY_HOME)) {   // inicio de la línea actual (con Ctrl, del texto)
        int pos = e->caret;
        if (ctrl) pos = 0;
        else while (pos > 0 && text[pos - 1] != '\n') pos--;
        MoveCaret(e, pos, shift);
    }
    if (IsKeyPressed(KEY_END)) {    // final de la línea actual (con Ctrl, del texto)
        int pos = e->caret;
        if (ctrl) pos = n;
        else while (pos < n && text[pos] != '\n') pos++;
        MoveCaret(e, pos, shift);
    }

    // Letras escritas en este fotograma (con tildes, ñ, etc.): sustituyen lo seleccionado
    for (int cp = GetCharPressed(); cp > 0; cp = GetCharPressed()) {
        if (cp < 32 || cp == 127) continue;
        int size = 0;
        const char *bytes = CodepointToUTF8(cp, &size);
        DeleteSelection(e, text);
        InsertAtCaret(e, text, capacity, bytes, size);
        changed = true;
    }

    // Si el texto ya no cabe, el símbolo crece (las etiquetas no tienen límite de ancho)
    Shape *s = EditedShape(e, doc);
    if (changed && s != NULL) ShapeGrowToFitText(s, PageGetSize(doc->page));
}

void TextEditorClickAt(TextEditor *e, const Document *doc, Vector2 world)
{
    int         capacity;
    const char *text = EditedText(e, doc, &capacity);
    TextLayout  layout;
    if (text == NULL || !EditedLayout(e, doc, &layout)) return;

    // ¿Es un clic seguido del anterior, en el mismo sitio? (1 → 2 → 3 → vuelve a 1)
    Vector2 screen = GetMousePosition();
    float   dx = screen.x - e->lastClickPos.x, dy = screen.y - e->lastClickPos.y;
    bool    same = GetTime() - e->lastClickTime < MULTI_CLICK_TIME &&
                   dx * dx + dy * dy <= MULTI_CLICK_DIST * MULTI_CLICK_DIST;
    e->clickCount    = same ? e->clickCount % 3 + 1 : 1;
    e->lastClickTime = GetTime();
    e->lastClickPos  = screen;

    int  pos   = PosFromPoint(text, &layout, world);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    if (e->clickCount == 1) {            // cursor (con Mayús, se amplía la selección)
        MoveCaret(e, pos, shift);
        e->dragging = true;
    } else if (e->clickCount == 2) {     // palabra
        int from, to;
        WordAt(text, pos, &from, &to);
        e->anchor   = from;
        e->caret    = to;
        e->dragging = false;
    } else {                             // todo el texto
        e->anchor   = 0;
        e->caret    = (int)strlen(text);
        e->dragging = false;
    }
}

void TextEditorMouseUpdate(TextEditor *e, const Document *doc, Vector2 world)
{
    if (!e->dragging) return;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) { e->dragging = false; return; }

    int         capacity;
    const char *text = EditedText(e, doc, &capacity);
    TextLayout  layout;
    if (text == NULL || !EditedLayout(e, doc, &layout)) return;
    e->caret = PosFromPoint(text, &layout, world);   // el ancla se queda donde se pulsó
}

bool TextEditorIsOverShape(const TextEditor *e, const Document *doc, Vector2 world)
{
    const Shape *s = EditedShape(e, doc);
    if (s != NULL) return ShapeHitTest(s, world);
    const Connection *c = EditedConnection(e, doc);
    return c != NULL && CheckCollisionPointRec(world, DocConnectionLabelBounds(doc, c));
}

void TextEditorDraw(const TextEditor *e, const Document *doc, Rectangle canvas,
                    const CanvasView *view)
{
    if (!e->active) return;
    int         capacity;
    const char *text = EditedText(e, doc, &capacity);
    TextLayout  layout;
    if (text == NULL || !EditedLayout(e, doc, &layout) || layout.count == 0) return;
    float px = 1.0f / view->zoom;

    UiBeginScissor(canvas);
    UiBeginCamera(CanvasViewCamera(view, canvas));

    // Etiqueta: un recuadro suave indica dónde se está escribiendo
    const Connection *c = EditedConnection(e, doc);
    if (c != NULL) DrawRectangleLinesEx(DocConnectionLabelBounds(doc, c), px, Fade(COL_ACCENT, 0.6f));

    if (HasSelection(e)) {
        // Fondo azul suave detrás de la parte seleccionada de cada línea. Si la selección
        // sigue en la línea siguiente, se marca también un poco el final (el salto o el espacio)
        int from = SelFrom(e), to = SelTo(e);
        for (int i = 0; i < layout.count; i++) {
            const TextLine *l = &layout.lines[i];
            int  lineEnd = l->start + l->length;
            int  a = (from > l->start) ? from : l->start;
            int  b = (to < lineEnd) ? to : lineEnd;
            bool tail = to > lineEnd && from <= lineEnd && i + 1 < layout.count;
            if (a > b || (a == b && !tail)) continue;

            float x0 = XOf(text, &layout, i, a), x1 = XOf(text, &layout, i, b);
            if (tail) x1 += layout.fontSize * 0.3f;
            DrawRectangleRec((Rectangle){ x0, l->y, x1 - x0, layout.lineHeight }, Fade(COL_ACCENT, 0.25f));
        }
    } else if (((int)(GetTime() * 2.0)) % 2 == 0) {
        // Cursor de texto parpadeante
        int             line = LineOf(&layout, e->caret);
        const TextLine *l    = &layout.lines[line];
        float           x    = XOf(text, &layout, line, e->caret);
        DrawLineEx((Vector2){ x, l->y }, (Vector2){ x, l->y + layout.fontSize * 1.1f },
                   1.5f * px, COL_TEXT);
    }

    UiEndCamera();
    UiEndScissor();
}
