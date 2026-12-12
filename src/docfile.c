// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "docfile.h"
#include "platform.h"

#define LINE_MAX_BYTES 4096

// ---------- Nombres que se escriben en el archivo ----------

static const char *TYPE_NAMES[SHAPE_TYPE_COUNT] = {
    [SHAPE_ENTITY]         = "entidad",
    [SHAPE_WEAK_ENTITY]    = "entidad_debil",
    [SHAPE_RELATION]       = "relacion",
    [SHAPE_IDENT_RELATION] = "relacion_identificadora",
    [SHAPE_ATTRIBUTE]      = "atributo",
    [SHAPE_MULTIVALUED]    = "atributo_multivalorado",
    [SHAPE_DERIVED]        = "atributo_derivado",
    [SHAPE_SPECIALIZATION] = "especializacion",
};

static const char *UNDERLINE_NAMES[3] = { "no", "continuo", "discontinuo" };
static const char *PAGE_NAMES[3]      = { "A5", "A4", "A3" };

static int FindName(const char *const *names, int count, const char *value)
{
    for (int i = 0; i < count; i++)
        if (names[i] != NULL && strcmp(names[i], value) == 0) return i;
    return -1;
}

// ---------- Escritura ----------

// Número con los decimales justos para que al leerlo vuelva a ser exactamente el mismo
// (130.123 se escribe "130.123", no "130.123001"). Devuelve un texto que dura hasta la
// siguiente llamada número 8 (hay varios en la misma línea)
static const char *Num(float v)
{
    static char ring[8][32];
    static int  next = 0;
    char *out = ring[next];
    next = (next + 1) % 8;
    for (int digits = 6; digits <= 9; digits++) {
        snprintf(out, 32, "%.*g", digits, v);
        if (strtof(out, NULL) == v) break;
    }
    return out;
}

// Texto entre comillas: las comillas, la barra invertida y los saltos de línea se escapan
static void WriteQuoted(FILE *f, const char *text)
{
    fputc('"', f);
    for (const char *p = text; *p; p++) {
        if (*p == '"' || *p == '\\') { fputc('\\', f); fputc(*p, f); }
        else if (*p == '\n')         { fputs("\\n", f); }
        else                         { fputc(*p, f); }
    }
    fputc('"', f);
}

static bool WriteDocument(const Document *doc, const char *path, const char *origin)
{
    FILE *f = PlatformFopen(path, "wb");   // "b": siempre saltos de línea LF
    if (f == NULL) return false;

    fprintf(f, "ENTIA %d\n", DOCFILE_VERSION);
    if (origin != NULL) {   // solo en las copias de recuperación
        fputs("origen ruta=", f);
        WriteQuoted(f, origin);
        fputc('\n', f);
    }
    fprintf(f, "hoja %s\n", PAGE_NAMES[doc->page]);
    fprintf(f, "siguiente_id %d\n", doc->nextId);

    for (int i = 0; i < doc->count; i++) {
        const Shape *s = &doc->shapes[i];
        fprintf(f, "simbolo id=%d tipo=%s x=%s y=%s ancho=%s alto=%s giro=%s letra=%s subrayado=%s texto=",
                s->id, TYPE_NAMES[s->type], Num(s->bounds.x), Num(s->bounds.y), Num(s->bounds.width),
                Num(s->bounds.height), Num(s->rotation), Num(s->fontSize), UNDERLINE_NAMES[s->underline]);
        WriteQuoted(f, s->text);
        fputc('\n', f);
    }

    for (int i = 0; i < doc->connCount; i++) {
        const Connection *c = &doc->conns[i];
        fprintf(f, "conexion id=%d desde=%d hasta=%d doble=%d flecha=%d ortogonal=%d",
                c->id, c->fromId, c->toId, c->doubleLine, c->arrow, c->orthogonal);
        if (c->fromAnchored) fprintf(f, " extremo_desde=%s,%s", Num(c->fromAnchor.x), Num(c->fromAnchor.y));
        if (c->toAnchored)   fprintf(f, " extremo_hasta=%s,%s", Num(c->toAnchor.x), Num(c->toAnchor.y));
        if (c->pointCount > 0) {
            fputs(" dobleces=\"", f);
            for (int k = 0; k < c->pointCount; k++)
                fprintf(f, "%s%s,%s", (k > 0) ? ";" : "", Num(c->points[k].x), Num(c->points[k].y));
            fputc('"', f);
        }
        fprintf(f, " letra_etiqueta=%s", Num(c->labelSize));
        if (c->labelPlaced)
            fprintf(f, " posicion_etiqueta=%s,%s,%s", Num(c->labelT), Num(c->labelOffset.x), Num(c->labelOffset.y));
        fputs(" etiqueta=", f);
        WriteQuoted(f, c->label);
        fputc('\n', f);
    }

    bool ok = !ferror(f);
    if (fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    return ok;
}

// Se escribe en "<archivo>.tmp" y, si todo ha ido bien, se cambia por el definitivo
static bool SaveSafely(const Document *doc, const char *path, const char *origin)
{
    char temp[PLATFORM_PATH_MAX + 8];
    snprintf(temp, sizeof temp, "%s.tmp", path);
    if (!WriteDocument(doc, temp, origin)) { PlatformDeleteFile(temp); return false; }
    if (!PlatformReplaceFile(temp, path))  { PlatformDeleteFile(temp); return false; }
    return true;
}

bool DocFileSave(const Document *doc, const char *path)
{
    return SaveSafely(doc, path, NULL);
}

bool DocFileSaveRecovery(const Document *doc, const char *path, const char *origin)
{
    return SaveSafely(doc, path, (origin != NULL) ? origin : "");
}

// ---------- Lectura ----------

// Una línea partida en palabra inicial y pares clave=valor
#define MAX_FIELDS 32
typedef struct {
    char *kind;
    char *keys[MAX_FIELDS];
    char *values[MAX_FIELDS];
    int   count;
} Line;

// Parte la línea (la modifica: pone '\0' y quita los escapes de los textos entre comillas)
static void ParseLine(char *text, Line *line)
{
    line->count = 0;
    char *p = text;
    while (*p == ' ') p++;
    line->kind = p;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = '\0';

    while (*p && line->count < MAX_FIELDS) {
        while (*p == ' ') p++;
        if (!*p) break;
        char *key = p;
        while (*p && *p != '=' && *p != ' ') p++;
        if (*p != '=') { while (*p && *p != ' ') p++; continue; }   // palabra suelta: se ignora
        *p++ = '\0';

        char *value = p;
        if (*p == '"') {   // texto entre comillas
            value = ++p;
            char *w = p;
            while (*p && *p != '"') {
                if (*p == '\\' && p[1]) {
                    p++;
                    *w++ = (*p == 'n') ? '\n' : *p;
                    p++;
                } else {
                    *w++ = *p++;
                }
            }
            if (*p == '"') p++;
            *w = '\0';
        } else {
            while (*p && *p != ' ') p++;
            if (*p) *p++ = '\0';
        }
        line->keys[line->count]   = key;
        line->values[line->count] = value;
        line->count++;
    }
}

static const char *Get(const Line *line, const char *key)
{
    for (int i = 0; i < line->count; i++)
        if (strcmp(line->keys[i], key) == 0) return line->values[i];
    return NULL;
}

static float GetFloat(const Line *line, const char *key, float fallback)
{
    const char *v = Get(line, key);
    return (v != NULL) ? strtof(v, NULL) : fallback;
}

static int GetInt(const Line *line, const char *key, int fallback)
{
    const char *v = Get(line, key);
    return (v != NULL) ? (int)strtol(v, NULL, 10) : fallback;
}

static bool GetPair(const Line *line, const char *key, Vector2 *out)
{
    const char *v = Get(line, key);
    return v != NULL && sscanf(v, "%f,%f", &out->x, &out->y) == 2;
}

static void CopyText(char *dest, size_t size, const char *src)
{
    if (src == NULL) { dest[0] = '\0'; return; }
    strncpy(dest, src, size - 1);
    dest[size - 1] = '\0';
    // Si se ha cortado en mitad de una letra UTF-8, se quita ese trozo
    size_t n = strlen(dest);
    while (n > 0 && ((unsigned char)dest[n - 1] & 0xC0) == 0x80) n--;
    if (n > 0 && ((unsigned char)dest[n - 1] & 0x80)) {
        unsigned char lead = (unsigned char)dest[n - 1];
        size_t need = (lead >= 0xF0) ? 4 : (lead >= 0xE0) ? 3 : (lead >= 0xC0) ? 2 : 1;
        if (strlen(dest) - (n - 1) < need) dest[n - 1] = '\0';
    }
}

static bool ReadShape(const Line *line, Shape *s)
{
    int type = FindName(TYPE_NAMES, SHAPE_TYPE_COUNT, Get(line, "tipo") ? Get(line, "tipo") : "");
    if (type < 0) return false;
    ShapeInit(s, GetInt(line, "id", -1), (ShapeType)type, (Vector2){ 0, 0 });
    s->bounds.x      = GetFloat(line, "x", 0);
    s->bounds.y      = GetFloat(line, "y", 0);
    s->bounds.width  = GetFloat(line, "ancho", s->bounds.width);
    s->bounds.height = GetFloat(line, "alto", s->bounds.height);
    s->rotation      = GetFloat(line, "giro", 0);
    s->fontSize      = GetFloat(line, "letra", s->fontSize);
    int ul = FindName(UNDERLINE_NAMES, 3, Get(line, "subrayado") ? Get(line, "subrayado") : "no");
    s->underline = (ul > 0) ? (Underline)ul : UNDERLINE_NONE;
    if (Get(line, "texto") != NULL) CopyText(s->text, sizeof s->text, Get(line, "texto"));
    return s->id > 0 && s->bounds.width > 0 && s->bounds.height > 0 && s->fontSize > 0;
}

static bool ReadConnection(const Line *line, Connection *c)
{
    ConnectionInit(c, GetInt(line, "id", -1), GetInt(line, "desde", -1), GetInt(line, "hasta", -1), CONN_KIND_LINE);
    c->doubleLine   = GetInt(line, "doble", 0) != 0;
    c->arrow        = GetInt(line, "flecha", 0) != 0;
    c->orthogonal   = GetInt(line, "ortogonal", 0) != 0;
    c->fromAnchored = GetPair(line, "extremo_desde", &c->fromAnchor);
    c->toAnchored   = GetPair(line, "extremo_hasta", &c->toAnchor);
    c->labelSize    = GetFloat(line, "letra_etiqueta", CONN_LABEL_FONT);
    CopyText(c->label, sizeof c->label, Get(line, "etiqueta"));

    const char *pos = Get(line, "posicion_etiqueta");
    if (pos != NULL && sscanf(pos, "%f,%f,%f", &c->labelT, &c->labelOffset.x, &c->labelOffset.y) == 3)
        c->labelPlaced = true;

    const char *bends = Get(line, "dobleces");
    for (const char *p = bends; p != NULL && *p && c->pointCount < CONN_MAX_POINTS; ) {
        Vector2 q;
        if (sscanf(p, "%f,%f", &q.x, &q.y) != 2) break;
        c->points[c->pointCount++] = q;
        p = strchr(p, ';');
        if (p != NULL) p++;
    }
    return c->id > 0 && c->fromId > 0 && c->toId > 0 && c->fromId != c->toId && c->labelSize > 0;
}

static void SetError(char *error, int size, const char *message)
{
    if (error != NULL && size > 0) snprintf(error, (size_t)size, "%s", message);
}

bool DocFileLoad(Document *doc, const char *path, char *error, int errorSize)
{
    FILE *f = PlatformFopen(path, "rb");
    if (f == NULL) { SetError(error, errorSize, "No se ha podido abrir el archivo."); return false; }

    Document loaded;
    DocInit(&loaded, PAGE_A4);
    char text[LINE_MAX_BYTES];
    int  lineNumber = 0, maxId = 0, fileNextId = 1;
    bool ok = true;
    SetError(error, errorSize, "");

    while (ok && fgets(text, sizeof text, f) != NULL) {
        lineNumber++;
        size_t n = strlen(text);
        while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == '\r')) text[--n] = '\0';
        if (lineNumber == 1 && (unsigned char)text[0] == 0xEF) memmove(text, text + 3, n - 2);  // BOM de UTF-8
        if (text[0] == '\0' || text[0] == '#') continue;   // líneas vacías y comentarios

        Line line;
        ParseLine(text, &line);

        // Lo que va detrás de la primera palabra (para las líneas "ENTIA 1", "hoja A4"...)
        const char *rest = text + strlen(line.kind) + 1;
        if (rest > text + n) rest = "";

        if (lineNumber == 1) {
            // Primera línea: "ENTIA <versión>". Si es de una versión más nueva se intenta abrir
            // igualmente (lo que no se entienda se ignora)
            if (strcmp(line.kind, "ENTIA") != 0) {
                SetError(error, errorSize, "El archivo no es un diagrama de Entia.");
                ok = false;
            }
            continue;
        }

        if (strcmp(line.kind, "hoja") == 0) {
            int page = FindName(PAGE_NAMES, 3, rest);
            if (page >= 0) loaded.page = (PageSize)page;
        } else if (strcmp(line.kind, "siguiente_id") == 0) {
            fileNextId = (int)strtol(rest, NULL, 10);
        } else if (strcmp(line.kind, "simbolo") == 0) {
            Shape s;
            if (!ReadShape(&line, &s) || DocFindById(&loaded, s.id) >= 0) continue;   // dañado: se omite
            Shape *added = DocAddShape(&loaded, s.type, (Vector2){ 0, 0 });
            if (added == NULL) { SetError(error, errorSize, "No hay memoria suficiente."); ok = false; break; }
            *added = s;
            if (s.id > maxId) maxId = s.id;
        } else if (strcmp(line.kind, "conexion") == 0) {
            Connection c;
            if (!ReadConnection(&line, &c)) continue;
            if (DocFindConnectionById(&loaded, c.id) >= 0 || DocFindById(&loaded, c.id) >= 0) continue;
            Connection *added = DocAddConnection(&loaded, c.fromId, c.toId, CONN_KIND_LINE);
            if (added == NULL) { SetError(error, errorSize, "No hay memoria suficiente."); ok = false; break; }
            *added = c;
            if (c.id > maxId) maxId = c.id;
        }
        // Cualquier otra línea (de una versión más nueva) se ignora
    }
    fclose(f);

    if (ok && lineNumber == 0) { SetError(error, errorSize, "El archivo está vacío."); ok = false; }

    // Conexiones cuyos símbolos no están (archivo dañado o editado a mano): se quitan
    for (int i = loaded.connCount - 1; ok && i >= 0; i--)
        if (DocFindById(&loaded, loaded.conns[i].fromId) < 0 || DocFindById(&loaded, loaded.conns[i].toId) < 0)
            DocRemoveConnectionAt(&loaded, i);

    if (!ok) { DocFree(&loaded); return false; }

    // Siguiente identificador: el guardado, pero nunca uno que ya se use
    loaded.nextId = (fileNextId > maxId) ? fileNextId : maxId + 1;
    DocFree(doc);
    *doc = loaded;
    return true;
}

bool DocFileReadOrigin(const char *path, char *origin, int originSize)
{
    origin[0] = '\0';
    FILE *f = PlatformFopen(path, "rb");
    if (f == NULL) return false;

    char text[LINE_MAX_BYTES];
    bool found = false;
    for (int i = 0; i < 4 && fgets(text, sizeof text, f) != NULL; i++) {   // va al principio
        size_t n = strlen(text);
        while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == '\r')) text[--n] = '\0';
        Line line;
        ParseLine(text, &line);
        if (strcmp(line.kind, "origen") == 0) {
            const char *v = Get(&line, "ruta");
            if (v != NULL) snprintf(origin, (size_t)originSize, "%s", v);
            found = true;
            break;
        }
    }
    fclose(f);
    return found;
}
