#include <stddef.h>
#include <string.h>
#include "texteditor.h"
#include "theme.h"

// ---------- Utilidades internas ----------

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

// Borra los bytes [from, to)
static void EraseRange(char *text, int from, int to)
{
    int n = (int)strlen(text);
    memmove(text + from, text + to, (size_t)(n - to + 1));   // +1: incluye el '\0'
}

// Inserta 'bytes' en la posición del cursor (si cabe)
static void InsertAtCaret(TextEditor *e, char *text, int capacity, const char *bytes, int size)
{
    int n = (int)strlen(text);
    if (n + size >= capacity) return;
    memmove(text + e->caret + size, text + e->caret, (size_t)(n - e->caret + 1));
    memcpy(text + e->caret, bytes, (size_t)size);
    e->caret += size;
}

// Si está todo seleccionado, lo siguiente que se haga reemplaza el texto entero
static void ClearIfSelectedAll(TextEditor *e, char *text)
{
    if (!e->selectAll) return;
    text[0]      = '\0';
    e->caret     = 0;
    e->selectAll = false;
}

static float AbsF(float v) { return (v < 0.0f) ? -v : v; }

// Línea en la que está el cursor de texto
static int CaretLine(const TextLayout *layout, int caret)
{
    int line = 0;
    for (int i = 0; i < layout->count; i++)
        if (layout->lines[i].start <= caret) line = i;
    return line;
}

// Posición horizontal (lienzo) del cursor de texto dentro de su línea
static float CaretX(const char *text, const TextLayout *layout, int caret)
{
    // Se mide desde el inicio de la línea hasta el cursor; así también cuentan los
    // espacios escritos al final, que el reparto en líneas no incluye
    const TextLine *l = &layout->lines[CaretLine(layout, caret)];
    return l->x + TextMeasureRange(text, l->start, caret - l->start, layout->fontSize, layout->bold);
}

// Posición del texto (en bytes) más cercana a la coordenada x dentro de la línea indicada
static int CaretFromX(const char *text, const TextLayout *layout, int line, float x)
{
    const TextLine *l    = &layout->lines[line];
    int             end  = l->start + l->length;
    int             best = l->start;
    float           bestDistance = AbsF(x - l->x);

    for (int pos = l->start; pos < end; ) {
        pos = NextCharStart(text, pos);
        if (pos > end) pos = end;
        float edge = l->x + TextMeasureRange(text, l->start, pos - l->start,
                                             layout->fontSize, layout->bold);
        if (AbsF(x - edge) < bestDistance) {
            bestDistance = AbsF(x - edge);
            best = pos;
        }
    }
    return best;
}

static bool KeyPressedOrRepeat(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

// ---------- Funciones públicas ----------

void TextEditorInit(TextEditor *e)
{
    e->active      = false;
    e->targetId    = -1;
    e->caret       = 0;
    e->selectAll   = false;
    e->original[0] = '\0';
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
    e->active    = true;
    e->caret     = (int)strlen(text);
    e->selectAll = true;   // al empezar, escribir sustituye el texto por defecto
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

void TextEditorCommit(TextEditor *e, Document *doc)
{
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text != NULL) TrimText(text);
    e->active    = false;
    e->selectAll = false;
}

void TextEditorCancel(TextEditor *e, Document *doc)
{
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text != NULL) memcpy(text, e->original, (size_t)capacity);
    e->active    = false;
    e->selectAll = false;
}

void TextEditorUpdate(TextEditor *e, Document *doc)
{
    int   capacity;
    char *text = EditedText(e, doc, &capacity);
    if (text == NULL) { e->active = false; return; }

    bool  ctrl  = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool  shift = IsKeyDown(KEY_LEFT_SHIFT)   || IsKeyDown(KEY_RIGHT_SHIFT);
    bool  changed = false;

    // Terminar: Esc descarta, Enter conserva (Mayús+Enter añade una línea)
    if (IsKeyPressed(KEY_ESCAPE)) { TextEditorCancel(e, doc); return; }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        if (!shift) { TextEditorCommit(e, doc); return; }
        ClearIfSelectedAll(e, text);
        InsertAtCaret(e, text, capacity, "\n", 1);
        changed = true;
    }

    // Ctrl+A: seleccionar todo el texto
    if (ctrl && IsKeyPressed(KEY_A)) e->selectAll = true;

    // Borrar hacia atrás y hacia delante
    if (KeyPressedOrRepeat(KEY_BACKSPACE)) {
        if (e->selectAll) ClearIfSelectedAll(e, text);
        else if (e->caret > 0) {
            int prev = PrevCharStart(text, e->caret);
            EraseRange(text, prev, e->caret);
            e->caret = prev;
        }
        changed = true;
    }
    if (KeyPressedOrRepeat(KEY_DELETE)) {
        if (e->selectAll) ClearIfSelectedAll(e, text);
        else EraseRange(text, e->caret, NextCharStart(text, e->caret));
        changed = true;
    }

    // Mover el cursor de texto
    int n = (int)strlen(text);
    if (KeyPressedOrRepeat(KEY_LEFT)) {
        e->caret = e->selectAll ? 0 : PrevCharStart(text, e->caret);
        e->selectAll = false;
    }
    if (KeyPressedOrRepeat(KEY_RIGHT)) {
        e->caret = e->selectAll ? n : NextCharStart(text, e->caret);
        e->selectAll = false;
    }
    if (KeyPressedOrRepeat(KEY_UP) || KeyPressedOrRepeat(KEY_DOWN)) {   // línea anterior / siguiente
        e->selectAll = false;
        TextLayout layout;
        if (EditedLayout(e, doc, &layout)) {
            int line   = CaretLine(&layout, e->caret);
            int target = line + (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN) ? 1 : -1);
            if (target >= 0 && target < layout.count)
                e->caret = CaretFromX(text, &layout, target, CaretX(text, &layout, e->caret));
        }
    }
    if (IsKeyPressed(KEY_HOME)) {   // inicio de la línea actual
        if (e->selectAll) { e->caret = 0; e->selectAll = false; }
        while (e->caret > 0 && text[e->caret - 1] != '\n') e->caret--;
    }
    if (IsKeyPressed(KEY_END)) {    // final de la línea actual
        if (e->selectAll) { e->caret = n; e->selectAll = false; }
        while (e->caret < n && text[e->caret] != '\n') e->caret++;
    }

    // Letras escritas en este fotograma (con tildes, ñ, etc.)
    for (int cp = GetCharPressed(); cp > 0; cp = GetCharPressed()) {
        if (cp < 32 || cp == 127) continue;
        int size = 0;
        const char *bytes = CodepointToUTF8(cp, &size);
        ClearIfSelectedAll(e, text);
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
    if (text == NULL || !EditedLayout(e, doc, &layout) || layout.count == 0) return;

    // Línea pulsada (si se pulsa por encima o por debajo del texto, la primera o la última)
    int line = (int)((world.y - layout.lines[0].y) / layout.lineHeight);
    if (line < 0)             line = 0;
    if (line >= layout.count) line = layout.count - 1;

    e->caret     = CaretFromX(text, &layout, line, world.x);
    e->selectAll = false;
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

    BeginScissorMode((int)canvas.x, (int)canvas.y, (int)canvas.width, (int)canvas.height);
    BeginMode2D(CanvasViewCamera(view, canvas));

    // Etiqueta: un recuadro suave indica dónde se está escribiendo
    const Connection *c = EditedConnection(e, doc);
    if (c != NULL) DrawRectangleLinesEx(DocConnectionLabelBounds(doc, c), px, Fade(COL_ACCENT, 0.6f));

    if (e->selectAll && text[0] != '\0') {
        // Todo seleccionado: fondo azul suave detrás de cada línea
        for (int i = 0; i < layout.count; i++) {
            const TextLine *l = &layout.lines[i];
            DrawRectangleRec((Rectangle){ l->x - 1, l->y, l->width + 2, layout.lineHeight },
                             Fade(COL_ACCENT, 0.25f));
        }
    } else if (((int)(GetTime() * 2.0)) % 2 == 0) {
        // Cursor de texto parpadeante
        const TextLine *l = &layout.lines[CaretLine(&layout, e->caret)];
        float           x = CaretX(text, &layout, e->caret);
        DrawLineEx((Vector2){ x, l->y }, (Vector2){ x, l->y + layout.fontSize * 1.1f },
                   1.5f * px, COL_TEXT);
    }

    EndMode2D();
    EndScissorMode();
}
