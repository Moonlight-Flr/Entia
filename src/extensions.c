// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "extensions.h"
#include "platform.h"
#include "version.h"
#include "uiscale.h"

#if defined(_WIN32)
    #define LIBRARY_NAME "extension.dll"
#else
    #define LIBRARY_NAME "extension.so"
#endif

#define OVERLAY_SHADOW 10   // ancho de la sombra suave alrededor de la imagen

typedef struct {
    void                 *library;
    const EntiaExtension *ext;
    EntiaHost             host;
    char                  folder[PLATFORM_PATH_MAX];
    Texture2D             texture;   // la imagen que muestra (si muestra alguna)
    unsigned int          serial;
    EntiaOverlay          overlay;
} Loaded;

static Loaded loaded[EXTENSIONS_MAX];
static int    count = 0;
static char   baseFolder[PLATFORM_PATH_MAX - 64];

static Rectangle canvasArea;   // zona del lienzo (para centrar y limitar las imágenes)

static char   pendingNotice[300];
static bool   pendingWarning = false;

// ---------- Lo que Entia ofrece a las extensiones ----------

static void HostNotice(const char *text, int warning)
{
    snprintf(pendingNotice, sizeof pendingNotice, "%s", text != NULL ? text : "");
    pendingWarning = (warning != 0);
}

static unsigned char *HostLoadImage(const char *path, int *width, int *height, int *frames)
{
    *width = *height = *frames = 0;
    FILE *f = PlatformFopen(path, "rb");   // (rutas con tildes también en Windows)
    if (f == NULL) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = (n > 0 && n < (256L << 20)) ? malloc((size_t)n) : NULL;
    if (data != NULL && fread(data, 1, (size_t)n, f) != (size_t)n) { free(data); data = NULL; }
    fclose(f);
    if (data == NULL) return NULL;

    const char *dot = strrchr(path, '.');
    int   frameCount = 1;
    Image img;
    if (dot != NULL && (strcmp(dot, ".gif") == 0 || strcmp(dot, ".GIF") == 0)) {
        img = LoadImageAnimFromMemory(".gif", data, (int)n, &frameCount);   // (siempre RGBA)
    } else {
        img = LoadImageFromMemory(dot != NULL ? dot : ".png", data, (int)n);
        if (img.data != NULL) ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    }
    free(data);
    if (img.data == NULL || frameCount <= 0) return NULL;
    *width  = img.width;
    *height = img.height;
    *frames = frameCount;
    return img.data;
}

static void HostFreeImage(unsigned char *pixels)
{
    if (pixels != NULL) MemFree(pixels);
}

// ---------- Cargar ----------

// Si falla una, se dice por qué; si fallan varias, cuáles
static int  failures = 0;
static char failedNames[200];

static void Problem(const char *name, const char *why)
{
    char text[300];
    size_t n = strlen(failedNames);
    snprintf(failedNames + n, sizeof failedNames - n, "%s%s", failures > 0 ? ", " : "", name);
    failures++;
    if (failures == 1) snprintf(text, sizeof text, "No se pudo cargar la extensión «%.60s»: %.180s", name, why);
    else               snprintf(text, sizeof text, "No se pudieron cargar %d extensiones: %.200s", failures, failedNames);
    HostNotice(text, 1);
}

static void LoadOne(const char *name, void *user)
{
    (void)user;
    if (count >= EXTENSIONS_MAX) return;
    Loaded *e = &loaded[count];
    memset(e, 0, sizeof *e);

    char sep = baseFolder[strlen(baseFolder) - 1];
    snprintf(e->folder, sizeof e->folder, "%s%s%c", baseFolder, name, sep);
    char path[PLATFORM_PATH_MAX + 32], error[200] = "";
    snprintf(path, sizeof path, "%s%s", e->folder, LIBRARY_NAME);
    FILE *probe = PlatformFopen(path, "rb");
    if (probe == NULL) return;   // carpeta sin biblioteca: no es una extensión
    fclose(probe);

    e->library = PlatformLibraryOpen(path, error, sizeof error);
    if (e->library == NULL) { Problem(name, error); return; }

    // (de puntero a función con memcpy: es la forma que permite el estándar)
    void *symbol = PlatformLibrarySymbol(e->library, ENTIA_EXTENSION_ENTRY);
    EntiaExtensionLoadFn entry = NULL;
    if (symbol != NULL) memcpy(&entry, &symbol, sizeof entry);
    if (entry == NULL) {
        Problem(name, "no es una extensión de Entia");
        PlatformLibraryClose(e->library);
        return;
    }

    e->host = (EntiaHost){
        .api        = ENTIA_EXTENSION_API,
        .appVersion = ENTIA_VERSION,
        .folder     = e->folder,
        .window     = GetWindowHandle(),
        .notice     = HostNotice,
        .loadImage  = HostLoadImage,
        .freeImage  = HostFreeImage,
    };
    e->ext = entry(&e->host);
    // (una de una versión anterior de la interfaz también vale; una más nueva, no)
    if (e->ext == NULL || e->ext->api < 1 || e->ext->api > ENTIA_EXTENSION_API) {
        Problem(name, e->ext == NULL ? "no ha podido arrancar" : "es para una versión más nueva de Entia");
        if (e->ext != NULL && e->ext->shutdown != NULL) e->ext->shutdown();
        PlatformLibraryClose(e->library);
        return;
    }
    count++;
}

// La carpeta "extensiones" siempre existe (vacía, con un LEEME.txt que explica qué va ahí),
// para que se vea dónde instalar una. Si junto al programa no se puede escribir, no pasa nada
static void CountFolder(const char *name, void *user) { (void)name; (*(int *)user)++; }

static void PrepareFolder(void)
{
    char folder[PLATFORM_PATH_MAX];
    snprintf(folder, sizeof folder, "%s", baseFolder);
    folder[strlen(folder) - 1] = '\0';   // (sin el separador del final)
    if (!PlatformMakeDirectory(folder)) return;

    int extensions = 0;
    PlatformListFolders(baseFolder, CountFolder, &extensions);
    char path[PLATFORM_PATH_MAX + 16];
    snprintf(path, sizeof path, "%sLEEME.txt", baseFolder);
    FILE *f = PlatformFopen(path, "rb");
    if (f != NULL) { fclose(f); return; }
    if (extensions > 0) return;   // ya hay extensiones: no hace falta explicarlo

    f = PlatformFopen(path, "w");
    if (f == NULL) return;
    fputs("Aquí van las extensiones de Entia.\n"
          "\n"
          "Cada extensión va en su propia carpeta, con su archivo " LIBRARY_NAME " dentro:\n"
          "\n"
          "    extensiones\n"
          "        agitar\n"
          "            " LIBRARY_NAME "\n"
          "            ...\n"
          "\n"
          "Para instalar una: con Entia cerrado, copia aquí su carpeta y abre Entia. Sus botones\n"
          "aparecen en la pestaña Extensiones, y la extensión se lista en Ayuda > Acerca de.\n"
          "\n"
          "Para quitarla: con Entia cerrado, borra su carpeta.\n"
          "\n"
          "Instala solo extensiones de quien te fíes: son programas que se ejecutan dentro de Entia.\n", f);
    fclose(f);
}

void ExtensionsLoad(void)
{
    count          = 0;
    failures       = 0;
    failedNames[0] = '\0';
    char dir[PLATFORM_PATH_MAX - 96];
    if (!PlatformExeDirectory(dir, sizeof dir)) return;
    snprintf(baseFolder, sizeof baseFolder, "%sextensiones%c", dir, dir[strlen(dir) - 1]);
    PrepareFolder();
    PlatformListFolders(baseFolder, LoadOne, NULL);
}

void ExtensionsUnload(void)
{
    for (int i = 0; i < count; i++) {
        if (loaded[i].ext->shutdown != NULL) loaded[i].ext->shutdown();
        if (loaded[i].texture.id != 0) UnloadTexture(loaded[i].texture);
        PlatformLibraryClose(loaded[i].library);
    }
    count = 0;
}

int                   ExtensionsCount(void)    { return count; }
const EntiaExtension *ExtensionsGet(int index) { return (index >= 0 && index < count) ? loaded[index].ext : NULL; }

// ---------- Lo que tiene cada una ----------

static int Clamp(int n, int max) { return n < 0 ? 0 : (n > max ? max : n); }

static int TogglesOf(const Loaded *e) { return e->ext->toggles != NULL ? Clamp(e->ext->toggleCount, ENTIA_MAX_TOGGLES) : 0; }
static int NumbersOf(const Loaded *e) { return e->ext->numbers != NULL ? Clamp(e->ext->numberCount, ENTIA_MAX_NUMBERS) : 0; }
static int ChoicesOf(const Loaded *e)   // (los desplegables son de la versión 2)
{
    if (e->ext->api < 2 || e->ext->choices == NULL) return 0;
    int n = Clamp(e->ext->choiceCount, ENTIA_MAX_CHOICES);
    for (int k = 0; k < n; k++) {   // uno con opciones de menos o de más no se usa (ni los que siguen)
        const EntiaChoice *c = &e->ext->choices[k];
        if (c->options == NULL || c->optionCount < 2 || c->optionCount > ENTIA_MAX_OPTIONS) return k;
    }
    return n;
}

const char *ExtensionsName(int index)
{
    return (index >= 0 && index < count && loaded[index].ext->name != NULL) ? loaded[index].ext->name : "";
}
int ExtensionsToggleCountOf(int index) { return (index >= 0 && index < count) ? TogglesOf(&loaded[index]) : 0; }
int ExtensionsNumberCountOf(int index) { return (index >= 0 && index < count) ? NumbersOf(&loaded[index]) : 0; }
int ExtensionsChoiceCountOf(int index) { return (index >= 0 && index < count) ? ChoicesOf(&loaded[index]) : 0; }

// ---------- Interruptores ----------

// El interruptor 'index' (contando los de todas) → extensión y su número dentro de ella
static bool FindToggle(int index, Loaded **owner, int *local)
{
    for (int i = 0; i < count; i++) {
        int n = TogglesOf(&loaded[i]);
        if (index >= 0 && index < n) { *owner = &loaded[i]; *local = index; return true; }
        index -= n;
    }
    return false;
}

int ExtensionsToggleCount(void)
{
    int total = 0;
    for (int i = 0; i < count; i++) total += TogglesOf(&loaded[i]);
    return total;
}

const char *ExtensionsToggleLabel(int index)
{
    Loaded *o; int k;
    return FindToggle(index, &o, &k) ? o->ext->toggles[k].label : "";
}

const char *ExtensionsToggleTooltip(int index)
{
    Loaded *o; int k;
    return FindToggle(index, &o, &k) ? o->ext->toggles[k].tooltip : "";
}

static bool Enabled(const Loaded *o, int kind, int local)
{
    return o->ext->api < 2 || o->ext->isEnabled == NULL || o->ext->isEnabled(kind, local) != 0;
}

bool ExtensionsToggleEnabled(int index)
{
    Loaded *o; int k;
    return FindToggle(index, &o, &k) && Enabled(o, ENTIA_CONTROL_TOGGLE, k);
}

bool ExtensionsToggleOn(int index)
{
    Loaded *o; int k;
    return FindToggle(index, &o, &k) && o->ext->toggles[k].on;
}

void ExtensionsToggleFlip(int index)
{
    Loaded *o; int k;
    if (!FindToggle(index, &o, &k) || !Enabled(o, ENTIA_CONTROL_TOGGLE, k)) return;
    o->ext->toggles[k].on = !o->ext->toggles[k].on;
    if (o->ext->onToggle != NULL) o->ext->onToggle(k);
}

// ---------- Ajustes numéricos ----------

static bool FindNumber(int index, Loaded **owner, int *local)
{
    for (int i = 0; i < count; i++) {
        int n = NumbersOf(&loaded[i]);
        if (index >= 0 && index < n) { *owner = &loaded[i]; *local = index; return true; }
        index -= n;
    }
    return false;
}

int ExtensionsNumberCount(void)
{
    int total = 0;
    for (int i = 0; i < count; i++) total += NumbersOf(&loaded[i]);
    return total;
}

const char *ExtensionsNumberLabel(int index)
{
    Loaded *o; int k;
    return FindNumber(index, &o, &k) && o->ext->numbers[k].label ? o->ext->numbers[k].label : "";
}

const char *ExtensionsNumberTooltip(int index)
{
    Loaded *o; int k;
    return FindNumber(index, &o, &k) && o->ext->numbers[k].tooltip ? o->ext->numbers[k].tooltip : "";
}

void ExtensionsNumberText(int index, char *out, int size)
{
    Loaded *o; int k;
    if (!FindNumber(index, &o, &k)) { snprintf(out, (size_t)size, "-"); return; }
    const EntiaNumber *n = &o->ext->numbers[k];
    snprintf(out, (size_t)size, "%d%s", n->value, n->suffix ? n->suffix : "");
}

bool ExtensionsNumberEnabled(int index)
{
    Loaded *o; int k;
    return FindNumber(index, &o, &k) && Enabled(o, ENTIA_CONTROL_NUMBER, k);
}

bool ExtensionsNumberCanStep(int index, int direction)
{
    Loaded *o; int k;
    if (!FindNumber(index, &o, &k) || !Enabled(o, ENTIA_CONTROL_NUMBER, k)) return false;
    const EntiaNumber *n = &o->ext->numbers[k];
    return direction < 0 ? n->value > n->min : n->value < n->max;
}

void ExtensionsNumberStep(int index, int direction)
{
    Loaded *o; int k;
    if (!FindNumber(index, &o, &k) || !Enabled(o, ENTIA_CONTROL_NUMBER, k)) return;
    EntiaNumber *n = &o->ext->numbers[k];
    int step = n->step > 0 ? n->step : 1;
    int v    = n->value + (direction < 0 ? -step : step);
    if (v < n->min) v = n->min;
    if (v > n->max) v = n->max;
    if (v == n->value) return;
    n->value = v;
    if (o->ext->onNumber != NULL) o->ext->onNumber(k);
}

// ---------- Desplegables ----------

static bool FindChoice(int index, Loaded **owner, int *local)
{
    for (int i = 0; i < count; i++) {
        int n = ChoicesOf(&loaded[i]);
        if (index >= 0 && index < n) { *owner = &loaded[i]; *local = index; return true; }
        index -= n;
    }
    return false;
}

int ExtensionsChoiceCount(void)
{
    int total = 0;
    for (int i = 0; i < count; i++) total += ChoicesOf(&loaded[i]);
    return total;
}

const char *ExtensionsChoiceLabel(int index)
{
    Loaded *o; int k;
    return FindChoice(index, &o, &k) && o->ext->choices[k].label ? o->ext->choices[k].label : "";
}

const char *ExtensionsChoiceTooltip(int index)
{
    Loaded *o; int k;
    return FindChoice(index, &o, &k) && o->ext->choices[k].tooltip ? o->ext->choices[k].tooltip : "";
}

int ExtensionsChoiceOptionCount(int index)
{
    Loaded *o; int k;
    return FindChoice(index, &o, &k) ? o->ext->choices[k].optionCount : 0;
}

const char *ExtensionsChoiceOption(int index, int option)
{
    Loaded *o; int k;
    if (!FindChoice(index, &o, &k) || option < 0 || option >= o->ext->choices[k].optionCount) return "";
    const char *text = o->ext->choices[k].options[option];
    return text != NULL ? text : "";
}

bool ExtensionsChoiceEnabled(int index)
{
    Loaded *o; int k;
    return FindChoice(index, &o, &k) && Enabled(o, ENTIA_CONTROL_CHOICE, k);
}

int ExtensionsChoiceSelected(int index)
{
    Loaded *o; int k;
    if (!FindChoice(index, &o, &k)) return -1;
    int sel = o->ext->choices[k].selected;
    return (sel >= 0 && sel < o->ext->choices[k].optionCount) ? sel : -1;
}

bool ExtensionsChoiceTry(int index, int option)
{
    Loaded *o; int k;
    if (!FindChoice(index, &o, &k) || option < 0 || option >= o->ext->choices[k].optionCount) return false;
    if (!Enabled(o, ENTIA_CONTROL_CHOICE, k)) return false;
    if (o->ext->onChoice != NULL && !o->ext->onChoice(k, option)) return false;   // la rechaza
    o->ext->choices[k].selected = option;
    return true;
}

// ---------- Cada fotograma ----------

void ExtensionsFrame(bool userActive, int canvasX, int canvasY, int canvasWidth, int canvasHeight)
{
    // Las extensiones reciben píxeles reales de la ventana; para dibujar lo que muestran se usa
    // la zona en unidades de interfaz (ver uiscale.h)
    float s = UiScale();
    canvasArea = (Rectangle){ canvasX / s, canvasY / s, canvasWidth / s, canvasHeight / s };
    EntiaFrame f = {
        .time = GetTime(), .dt = GetFrameTime(),
        .windowWidth = GetScreenWidth(), .windowHeight = GetScreenHeight(),
        .userActive = userActive ? 1 : 0,
        .canvasX = canvasX, .canvasY = canvasY, .canvasWidth = canvasWidth, .canvasHeight = canvasHeight,
    };
    for (int i = 0; i < count; i++) {
        Loaded *e = &loaded[i];
        e->overlay = (EntiaOverlay){ 0 };
        if (e->ext->frame != NULL) e->ext->frame(&f, &e->overlay);
        const EntiaOverlay *o = &e->overlay;

        // Textura de lo que quiere mostrar: se rehace si cambia el tamaño, se actualiza si
        // cambian los píxeles y se suelta cuando ya no muestra nada
        if (o->pixels == NULL || o->width <= 0 || o->height <= 0) {
            if (e->texture.id != 0) { UnloadTexture(e->texture); e->texture = (Texture2D){ 0 }; }
            continue;
        }
        if (e->texture.id == 0 || e->texture.width != o->width || e->texture.height != o->height) {
            if (e->texture.id != 0) UnloadTexture(e->texture);
            Image img = { (void *)o->pixels, o->width, o->height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
            e->texture = LoadTextureFromImage(img);
            SetTextureFilter(e->texture, TEXTURE_FILTER_BILINEAR);
            e->serial = o->serial;
        } else if (o->serial != e->serial) {
            UpdateTexture(e->texture, o->pixels);
            e->serial = o->serial;
        }
    }
}

void ExtensionsDrawOverlays(void)
{
    Rectangle c = canvasArea;
    for (int i = 0; i < count; i++) {
        Loaded *e = &loaded[i];
        if (e->texture.id == 0 || e->overlay.alpha <= 0.0f) continue;
        float a = e->overlay.alpha > 1.0f ? 1.0f : e->overlay.alpha;

        // Tamaño pedido (o el de la imagen), sin salirse del lienzo (dejando sitio a la sombra)
        float w = (float)(e->overlay.drawWidth  > 0 ? e->overlay.drawWidth  : e->texture.width)  / UiScale();
        float h = (float)(e->overlay.drawHeight > 0 ? e->overlay.drawHeight : e->texture.height) / UiScale();
        float maxW = c.width - 2 * OVERLAY_SHADOW, maxH = c.height - 2 * OVERLAY_SHADOW;
        if (maxW < 1.0f || maxH < 1.0f) continue;
        float scale = 1.0f;
        if (w * scale > maxW) scale = maxW / w;
        if (h * scale > maxH) scale = maxH / h;
        w *= scale;
        h *= scale;
        Rectangle dest = { c.x + (c.width - w) / 2, c.y + (c.height - h) / 2, w, h };

        // Sombra suave: varios rectángulos cada vez más grandes y más transparentes
        for (int k = OVERLAY_SHADOW; k >= 1; k -= 2)
            DrawRectangleRounded((Rectangle){ dest.x - k, dest.y - k + 3, w + 2 * k, h + 2 * k }, 0.08f, 6,
                                 Fade(BLACK, 0.05f * a));
        DrawTexturePro(e->texture, (Rectangle){ 0, 0, (float)e->texture.width, (float)e->texture.height },
                       dest, (Vector2){ 0, 0 }, 0.0f, Fade(WHITE, a));
    }
}

bool ExtensionsTakeNotice(char *out, int size, bool *warning)
{
    if (pendingNotice[0] == '\0') return false;
    snprintf(out, (size_t)size, "%s", pendingNotice);
    *warning = pendingWarning;
    pendingNotice[0] = '\0';
    return true;
}

bool ExtensionsShowingOverlay(void)
{
    for (int i = 0; i < count; i++)
        if (loaded[i].texture.id != 0 && loaded[i].overlay.alpha > 0.0f) return true;
    return false;
}
