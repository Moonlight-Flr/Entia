#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L   // popen y pclose (para zenity)
#endif
#include <string.h>
#include "platform.h"

// Añade ".entia" si la ruta no termina así
static void EnsureExtension(char *path, int size)
{
    const char *ext = ".entia";
    size_t n = strlen(path), e = strlen(ext);
    if (n >= e && strcmp(path + n - e, ext) == 0) return;
    if (n + e + 1 <= (size_t)size) strcat(path, ext);
}

#if defined(_WIN32)
// =====================================================================================
// Windows: ventanas estándar de Windows (comdlg32) y MessageBox
// =====================================================================================
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>

#define WIDE_MAX 4096

static bool ToWide(const char *text, wchar_t *out, int outCount)
{
    return MultiByteToWideChar(CP_UTF8, 0, text, -1, out, outCount) > 0;
}

static bool ToUtf8(const wchar_t *text, char *out, int outSize)
{
    return WideCharToMultiByte(CP_UTF8, 0, text, -1, out, outSize, NULL, NULL) > 0;
}

// Filtro de tipos de archivo: pares "descripción\0patrón\0", terminado en \0\0
static const wchar_t FILTER[] = L"Diagramas de Entia (*.entia)\0*.entia\0Todos los archivos (*.*)\0*.*\0";

static OPENFILENAMEW DialogSetup(wchar_t *file, const wchar_t *title)
{
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner   = GetActiveWindow();   // la ventana de Entia (el diálogo queda encima)
    ofn.lpstrFilter = FILTER;
    ofn.lpstrFile   = file;
    ofn.nMaxFile    = WIDE_MAX;
    ofn.lpstrTitle  = title;
    ofn.lpstrDefExt = L"entia";
    return ofn;
}

bool PlatformSaveDialog(const char *suggested, char *out, int outSize)
{
    wchar_t file[WIDE_MAX] = L"";
    if (suggested != NULL) ToWide(suggested, file, WIDE_MAX);

    OPENFILENAMEW ofn = DialogSetup(file, L"Guardar diagrama");
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn) || !ToUtf8(file, out, outSize)) return false;
    EnsureExtension(out, outSize);
    return true;
}

bool PlatformOpenDialog(char *out, int outSize)
{
    wchar_t file[WIDE_MAX] = L"";
    OPENFILENAMEW ofn = DialogSetup(file, L"Abrir diagrama");
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&ofn) && ToUtf8(file, out, outSize);
}

AskResult PlatformAskSaveChanges(const char *docName)
{
    char    text[600];
    wchar_t wide[600];
    snprintf(text, sizeof text, "¿Quieres guardar los cambios de «%s»?", docName);
    ToWide(text, wide, 600);

    switch (MessageBoxW(GetActiveWindow(), wide, L"Entia", MB_YESNOCANCEL | MB_ICONWARNING)) {
        case IDYES: return ASK_SAVE;
        case IDNO:  return ASK_DISCARD;
        default:    return ASK_CANCEL;
    }
}

void PlatformShowError(const char *message)
{
    wchar_t wide[1200];
    ToWide(message, wide, 1200);
    MessageBoxW(GetActiveWindow(), wide, L"Entia", MB_OK | MB_ICONERROR);
}

FILE *PlatformFopen(const char *path, const char *mode)
{
    wchar_t widePath[WIDE_MAX], wideMode[16];
    if (!ToWide(path, widePath, WIDE_MAX) || !ToWide(mode, wideMode, 16)) return NULL;
    return _wfopen(widePath, wideMode);
}

#else
// =====================================================================================
// Linux (y otros): ventanas de zenity
// =====================================================================================

// Copia 'text' entre comillas simples para la terminal (las ' internas se escapan)
static void ShellQuote(const char *text, char *out, size_t size)
{
    size_t n = 0;
    if (n + 1 < size) out[n++] = '\'';
    for (const char *p = text; *p && n + 5 < size; p++) {
        if (*p == '\'') { memcpy(out + n, "'\\''", 4); n += 4; }
        else out[n++] = *p;
    }
    if (n + 1 < size) out[n++] = '\'';
    out[n] = '\0';
}

// Ejecuta un comando y lee la primera línea que escribe. Devuelve el código de salida
static int RunAndRead(const char *command, char *out, int outSize)
{
    out[0] = '\0';
    FILE *pipe = popen(command, "r");
    if (pipe == NULL) return -1;
    if (fgets(out, outSize, pipe) != NULL) {
        size_t n = strlen(out);
        if (n > 0 && out[n - 1] == '\n') out[n - 1] = '\0';
    }
    return pclose(pipe);
}

bool PlatformSaveDialog(const char *suggested, char *out, int outSize)
{
    char quoted[PLATFORM_PATH_MAX * 2] = "''", command[PLATFORM_PATH_MAX * 3];
    if (suggested != NULL) ShellQuote(suggested, quoted, sizeof quoted);
    snprintf(command, sizeof command,
             "zenity --file-selection --save --confirm-overwrite --title='Guardar diagrama' "
             "--file-filter='Diagramas de Entia | *.entia' --filename=%s 2>/dev/null", quoted);
    if (RunAndRead(command, out, outSize) != 0 || out[0] == '\0') return false;
    EnsureExtension(out, outSize);
    return true;
}

bool PlatformOpenDialog(char *out, int outSize)
{
    const char *command = "zenity --file-selection --title='Abrir diagrama' "
                          "--file-filter='Diagramas de Entia | *.entia' 2>/dev/null";
    return RunAndRead(command, out, outSize) == 0 && out[0] != '\0';
}

AskResult PlatformAskSaveChanges(const char *docName)
{
    char text[600], quoted[1300], command[1600], answer[64];
    snprintf(text, sizeof text, "¿Quieres guardar los cambios de «%s»?", docName);
    ShellQuote(text, quoted, sizeof quoted);
    snprintf(command, sizeof command,
             "zenity --question --title=Entia --text=%s --ok-label=Guardar "
             "--cancel-label=Cancelar --extra-button='No guardar' 2>/dev/null", quoted);
    int code = RunAndRead(command, answer, sizeof answer);
    if (code == 0) return ASK_SAVE;
    if (strcmp(answer, "No guardar") == 0) return ASK_DISCARD;
    return ASK_CANCEL;
}

void PlatformShowError(const char *message)
{
    char quoted[2600], command[2800], unused[8];
    ShellQuote(message, quoted, sizeof quoted);
    snprintf(command, sizeof command, "zenity --error --title=Entia --text=%s 2>/dev/null", quoted);
    RunAndRead(command, unused, sizeof unused);
}

FILE *PlatformFopen(const char *path, const char *mode)
{
    return fopen(path, mode);   // en Linux las rutas ya son UTF-8
}
#endif
