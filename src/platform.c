#if !defined(_WIN32)
#define _DEFAULT_SOURCE           // popen, pclose, readlink, flock...
#endif
#include <stdlib.h>
#include <string.h>
#include "platform.h"

// Añade ".ext" si la ruta no termina así
static void EnsureExtension(char *path, int size, const char *ext)
{
    char dotted[16];
    snprintf(dotted, sizeof dotted, ".%s", ext);
    size_t n = strlen(path), e = strlen(dotted);
    if (n >= e && strcmp(path + n - e, dotted) == 0) return;
    if (n + e + 1 <= (size_t)size) strcat(path, dotted);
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

// Filtro de tipos de archivo para la ventana: "descripción (*.ext)\0*.ext\0" y
// "Todos los archivos\0*.*\0", terminado en \0\0. Se construye pieza a pieza porque lleva \0 dentro
static void BuildFilter(const char *description, const char *ext, wchar_t *out, int outCount)
{
    char first[200], pattern[32];
    snprintf(first, sizeof first, "%s (*.%s)", description, ext);
    snprintf(pattern, sizeof pattern, "*.%s", ext);
    const char *parts[4] = { first, pattern, "Todos los archivos (*.*)", "*.*" };

    int n = 0;
    for (int i = 0; i < 4; i++) {
        int written = MultiByteToWideChar(CP_UTF8, 0, parts[i], -1, out + n, outCount - n - 1);
        if (written <= 0) break;
        n += written;   // incluye el \0 de cada pieza
    }
    out[n] = L'\0';    // el \0 final extra
}

static OPENFILENAMEW DialogSetup(wchar_t *file, const wchar_t *title, const wchar_t *filter,
                                 const wchar_t *defExt)
{
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner   = GetActiveWindow();   // la ventana de Entia (el diálogo queda encima)
    ofn.lpstrFilter = filter;
    ofn.lpstrFile   = file;
    ofn.nMaxFile    = WIDE_MAX;
    ofn.lpstrTitle  = title;
    ofn.lpstrDefExt = defExt;
    return ofn;
}

bool PlatformSaveDialog(const char *title, const char *ext, const char *description,
                        const char *suggested, char *out, int outSize)
{
    wchar_t file[WIDE_MAX] = L"", wideTitle[200], filter[400], wideExt[16];
    if (suggested != NULL) ToWide(suggested, file, WIDE_MAX);
    ToWide(title, wideTitle, 200);
    ToWide(ext, wideExt, 16);
    BuildFilter(description, ext, filter, 400);

    OPENFILENAMEW ofn = DialogSetup(file, wideTitle, filter, wideExt);
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn) || !ToUtf8(file, out, outSize)) return false;
    EnsureExtension(out, outSize, ext);
    return true;
}

bool PlatformOpenDialog(char *out, int outSize)
{
    wchar_t file[WIDE_MAX] = L"", filter[400];
    BuildFilter("Diagramas de Entia", "entia", filter, 400);
    OPENFILENAMEW ofn = DialogSetup(file, L"Abrir diagrama", filter, L"entia");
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

bool PlatformAskYesNo(const char *message)
{
    wchar_t wide[1200];
    ToWide(message, wide, 1200);
    return MessageBoxW(GetActiveWindow(), wide, L"Entia", MB_YESNO | MB_ICONQUESTION) == IDYES;
}

static bool CanWriteIn(const wchar_t *dir)
{
    wchar_t test[WIDE_MAX];
    swprintf(test, WIDE_MAX, L"%lsentia_prueba.tmp", dir);
    HANDLE h = CreateFileW(test, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

bool PlatformDataDirectory(char *out, int outSize)
{
    // 1) Junto al programa
    wchar_t dir[WIDE_MAX];
    DWORD n = GetModuleFileNameW(NULL, dir, WIDE_MAX);
    if (n > 0 && n < WIDE_MAX) {
        wchar_t *slash = wcsrchr(dir, L'\\');
        if (slash != NULL) {
            slash[1] = L'\0';
            if (CanWriteIn(dir)) return ToUtf8(dir, out, outSize);
        }
    }
    // 2) Carpeta de datos del usuario (%LOCALAPPDATA%\Entia\)
    const wchar_t *local = _wgetenv(L"LOCALAPPDATA");
    if (local == NULL) return false;
    swprintf(dir, WIDE_MAX, L"%ls\\Entia\\", local);
    CreateDirectoryW(dir, NULL);
    return ToUtf8(dir, out, outSize);
}

bool PlatformMakeDirectory(const char *path)
{
    wchar_t wide[WIDE_MAX];
    if (!ToWide(path, wide, WIDE_MAX)) return false;
    return CreateDirectoryW(wide, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}

bool PlatformDeleteFile(const char *path)
{
    wchar_t wide[WIDE_MAX];
    return ToWide(path, wide, WIDE_MAX) && DeleteFileW(wide);
}

bool PlatformReplaceFile(const char *source, const char *destination)
{
    wchar_t from[WIDE_MAX], to[WIDE_MAX];
    if (!ToWide(source, from, WIDE_MAX) || !ToWide(destination, to, WIDE_MAX)) return false;
    return MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

void PlatformListFiles(const char *directory, const char *suffix,
                       void (*visit)(const char *name, void *user), void *user)
{
    char    pattern[PLATFORM_PATH_MAX];
    wchar_t widePattern[WIDE_MAX];
    snprintf(pattern, sizeof pattern, "%s*%s", directory, suffix);
    if (!ToWide(pattern, widePattern, WIDE_MAX)) return;

    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW(widePattern, &found);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char name[PLATFORM_PATH_MAX];
        if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && ToUtf8(found.cFileName, name, sizeof name))
            visit(name, user);
    } while (FindNextFileW(h, &found));
    FindClose(h);
}

unsigned PlatformProcessId(void) { return (unsigned)GetCurrentProcessId(); }

bool PlatformSamePath(const char *a, const char *b)
{
    for (;; a++, b++) {
        char ca = (*a == '/') ? '\\' : *a, cb = (*b == '/') ? '\\' : *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        if (ca == '\0') return true;
    }
}

bool PlatformExeDirectory(char *out, int outSize)
{
    wchar_t dir[WIDE_MAX];
    DWORD   n = GetModuleFileNameW(NULL, dir, WIDE_MAX);
    if (n == 0 || n >= WIDE_MAX) return false;
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash == NULL) return false;
    slash[1] = L'\0';
    return ToUtf8(dir, out, outSize);
}

void PlatformListFolders(const char *directory, void (*visit)(const char *name, void *user), void *user)
{
    char    pattern[PLATFORM_PATH_MAX];
    wchar_t widePattern[WIDE_MAX];
    snprintf(pattern, sizeof pattern, "%s*", directory);
    if (!ToWide(pattern, widePattern, WIDE_MAX)) return;

    WIN32_FIND_DATAW found;
    HANDLE h = FindFirstFileW(widePattern, &found);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char name[PLATFORM_PATH_MAX];
        if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcscmp(found.cFileName, L".") != 0 &&
            wcscmp(found.cFileName, L"..") != 0 && ToUtf8(found.cFileName, name, sizeof name))
            visit(name, user);
    } while (FindNextFileW(h, &found));
    FindClose(h);
}

bool PlatformCopyImage(const unsigned char *rgb, int width, int height, int ppm, void *window)
{
    // Formato DIB (el que entienden Word, LibreOffice, Paint...): cabecera + filas de abajo
    // arriba en BGR, cada una rellena hasta múltiplo de 4 bytes
    size_t  stride = ((size_t)width * 3 + 3) & ~(size_t)3;
    HGLOBAL mem    = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + stride * (size_t)height);
    if (mem == NULL) return false;
    unsigned char *data = GlobalLock(mem);
    if (data == NULL) { GlobalFree(mem); return false; }
    BITMAPINFOHEADER *bi = (BITMAPINFOHEADER *)data;
    memset(bi, 0, sizeof *bi);
    bi->biSize          = sizeof *bi;
    bi->biWidth         = width;
    bi->biHeight        = height;   // positivo: de abajo arriba
    bi->biPlanes        = 1;
    bi->biBitCount      = 24;
    bi->biCompression   = BI_RGB;
    bi->biSizeImage     = (DWORD)(stride * (size_t)height);
    bi->biXPelsPerMeter = ppm;
    bi->biYPelsPerMeter = ppm;
    unsigned char *pixels = data + sizeof *bi;
    for (int y = 0; y < height; y++) {
        const unsigned char *src = rgb + (size_t)y * width * 3;
        unsigned char       *dst = pixels + (size_t)(height - 1 - y) * stride;
        memset(dst, 0, stride);
        for (int x = 0; x < width; x++) {
            dst[x * 3 + 0] = src[x * 3 + 2];
            dst[x * 3 + 1] = src[x * 3 + 1];
            dst[x * 3 + 2] = src[x * 3 + 0];
        }
    }
    GlobalUnlock(mem);

    // (con una ventana: si no, Windows no deja poner nada en el portapapeles)
    if (!OpenClipboard((HWND)window)) { GlobalFree(mem); return false; }
    EmptyClipboard();
    bool ok = SetClipboardData(CF_DIB, mem) != NULL;   // si sale bien, el portapapeles se queda la memoria
    CloseClipboard();
    if (!ok) GlobalFree(mem);
    return ok;
}

// ---------- Bibliotecas (extensiones) ----------

void *PlatformLibraryOpen(const char *path, char *error, int errorSize)
{
    wchar_t wide[WIDE_MAX];
    if (!ToWide(path, wide, WIDE_MAX)) { snprintf(error, (size_t)errorSize, "ruta no válida"); return NULL; }
    // Que las .dll que necesite se busquen también en su propia carpeta
    HMODULE lib = LoadLibraryExW(wide, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (lib == NULL) snprintf(error, (size_t)errorSize, "Windows no la pudo cargar (error %lu)", (unsigned long)GetLastError());
    return (void *)lib;
}

void *PlatformLibrarySymbol(void *library, const char *name)
{
    return (void *)GetProcAddress((HMODULE)library, name);
}

void PlatformLibraryClose(void *library)
{
    if (library != NULL) FreeLibrary((HMODULE)library);
}

// ---------- Procesos ----------

bool PlatformSpawnSelf(const char *arg1, const char *arg2, PlatformProcess *out)
{
    out->active = false;
    wchar_t exe[WIDE_MAX], a1[64], a2[64];
    DWORD n = GetModuleFileNameW(NULL, exe, WIDE_MAX);
    if (n == 0 || n >= WIDE_MAX) return false;
    if (!ToWide(arg1, a1, 64) || !ToWide(arg2, a2, 64)) return false;

    // Línea de órdenes: "ruta del exe" arg1 arg2 (CreateProcessW puede modificarla: va en un buffer)
    wchar_t command[WIDE_MAX + 140];
    wcscpy(command, L"\"");
    wcscat(command, exe);
    wcscat(command, L"\" ");
    wcscat(command, a1);
    wcscat(command, L" ");
    wcscat(command, a2);

    STARTUPINFOW        si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    memset(&pi, 0, sizeof pi);
    si.cb = sizeof si;
    if (!CreateProcessW(exe, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return false;
    CloseHandle(pi.hThread);
    out->handle = pi.hProcess;
    out->pid    = (long)pi.dwProcessId;
    out->active = true;
    return true;
}

bool PlatformProcessRunning(PlatformProcess *p)
{
    if (!p->active) return false;
    if (WaitForSingleObject((HANDLE)p->handle, 0) == WAIT_TIMEOUT) return true;
    CloseHandle((HANDLE)p->handle);   // ya terminó
    p->active = false;
    return false;
}

void PlatformProcessKill(PlatformProcess *p)
{
    if (!PlatformProcessRunning(p)) return;
    TerminateProcess((HANDLE)p->handle, 0);
    WaitForSingleObject((HANDLE)p->handle, 1000);
    CloseHandle((HANDLE)p->handle);
    p->active = false;
}

bool PlatformProcessAlive(unsigned pid)
{
    HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)pid);
    if (h == NULL) return false;
    bool alive = WaitForSingleObject(h, 0) == WAIT_TIMEOUT;
    CloseHandle(h);
    return alive;
}

struct PlatformLock { HANDLE handle; };

PlatformLock *PlatformLockAcquire(const char *path)
{
    wchar_t wide[WIDE_MAX];
    if (!ToWide(path, wide, WIDE_MAX)) return NULL;
    // Sin compartir y con "borrar al cerrar": si Entia se cierra de golpe, Windows lo borra solo
    HANDLE h = CreateFileW(wide, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    PlatformLock *lock = malloc(sizeof *lock);
    if (lock == NULL) { CloseHandle(h); return NULL; }
    lock->handle = h;
    return lock;
}

void PlatformLockRelease(PlatformLock *lock)
{
    if (lock == NULL) return;
    CloseHandle(lock->handle);   // al cerrarlo, el archivo se borra
    free(lock);
}

bool PlatformLockIsHeld(const char *path)
{
    // El archivo solo existe mientras algún Entia lo tiene abierto
    wchar_t wide[WIDE_MAX];
    return ToWide(path, wide, WIDE_MAX) && GetFileAttributesW(wide) != INVALID_FILE_ATTRIBUTES;
}

#else
// =====================================================================================
// Linux (y otros): ventanas de zenity
// =====================================================================================
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <dlfcn.h>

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

bool PlatformSaveDialog(const char *title, const char *ext, const char *description,
                        const char *suggested, char *out, int outSize)
{
    char quoted[PLATFORM_PATH_MAX * 2] = "''", quotedTitle[400], filter[300], quotedFilter[700];
    char command[PLATFORM_PATH_MAX * 4];
    if (suggested != NULL) ShellQuote(suggested, quoted, sizeof quoted);
    ShellQuote(title, quotedTitle, sizeof quotedTitle);
    snprintf(filter, sizeof filter, "%s | *.%s", description, ext);
    ShellQuote(filter, quotedFilter, sizeof quotedFilter);
    snprintf(command, sizeof command,
             "zenity --file-selection --save --confirm-overwrite --title=%s "
             "--file-filter=%s --filename=%s 2>/dev/null", quotedTitle, quotedFilter, quoted);
    if (RunAndRead(command, out, outSize) != 0 || out[0] == '\0') return false;
    EnsureExtension(out, outSize, ext);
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
bool PlatformAskYesNo(const char *message)
{
    char quoted[2600], command[2800], unused[8];
    ShellQuote(message, quoted, sizeof quoted);
    snprintf(command, sizeof command,
             "zenity --question --title=Entia --text=%s --ok-label=Sí --cancel-label=No 2>/dev/null", quoted);
    return RunAndRead(command, unused, sizeof unused) == 0;
}

static bool CanWriteIn(const char *dir)
{
    char test[PLATFORM_PATH_MAX + 32];
    snprintf(test, sizeof test, "%sentia_prueba.tmp", dir);
    FILE *f = fopen(test, "wb");
    if (f == NULL) return false;
    fclose(f);
    remove(test);
    return true;
}

bool PlatformDataDirectory(char *out, int outSize)
{
    // 1) Junto al programa
    char exe[PLATFORM_PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) {
        exe[n] = '\0';
        char *slash = strrchr(exe, '/');
        if (slash != NULL) {
            slash[1] = '\0';
            if (CanWriteIn(exe)) { snprintf(out, (size_t)outSize, "%s", exe); return true; }
        }
    }
    // 2) ~/.local/share/entia/
    const char *home = getenv("HOME");
    if (home == NULL) return false;
    char dir[PLATFORM_PATH_MAX];
    snprintf(dir, sizeof dir, "%s/.local/share", home);
    mkdir(dir, 0755);
    snprintf(out, (size_t)outSize, "%s/.local/share/entia/", home);
    mkdir(out, 0755);
    return true;
}

bool PlatformMakeDirectory(const char *path)
{
    return mkdir(path, 0755) == 0 || errno == EEXIST;
}

bool PlatformDeleteFile(const char *path) { return remove(path) == 0; }

bool PlatformReplaceFile(const char *source, const char *destination)
{
    return rename(source, destination) == 0;   // en Linux, rename ya sustituye de una vez
}

void PlatformListFiles(const char *directory, const char *suffix,
                       void (*visit)(const char *name, void *user), void *user)
{
    DIR *dir = opendir(directory);
    if (dir == NULL) return;
    size_t sl = strlen(suffix);
    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        size_t n = strlen(e->d_name);
        if (n >= sl && strcmp(e->d_name + n - sl, suffix) == 0) visit(e->d_name, user);
    }
    closedir(dir);
}

unsigned PlatformProcessId(void) { return (unsigned)getpid(); }

bool PlatformSamePath(const char *a, const char *b)
{
    return strcmp(a, b) == 0;
}

bool PlatformExeDirectory(char *out, int outSize)
{
    char    exe[PLATFORM_PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0) return false;
    exe[n] = '\0';
    char *slash = strrchr(exe, '/');
    if (slash == NULL) return false;
    slash[1] = '\0';
    return snprintf(out, (size_t)outSize, "%s", exe) < outSize;
}

void PlatformListFolders(const char *directory, void (*visit)(const char *name, void *user), void *user)
{
    DIR *dir = opendir(directory);
    if (dir == NULL) return;
    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char full[PLATFORM_PATH_MAX * 2];
        struct stat st;
        snprintf(full, sizeof full, "%s%s", directory, e->d_name);
        if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) visit(e->d_name, user);
    }
    closedir(dir);
}

bool PlatformCopyImage(const unsigned char *rgb, int width, int height, int ppm, void *window)
{
    (void)rgb; (void)width; (void)height; (void)ppm; (void)window;
    return false;   // por ahora solo en Windows
}

// ---------- Bibliotecas (extensiones) ----------

void *PlatformLibraryOpen(const char *path, char *error, int errorSize)
{
    void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (lib == NULL) snprintf(error, (size_t)errorSize, "%s", dlerror());
    return lib;
}

void *PlatformLibrarySymbol(void *library, const char *name)
{
    return dlsym(library, name);
}

void PlatformLibraryClose(void *library)
{
    if (library != NULL) dlclose(library);
}

// ---------- Procesos ----------

bool PlatformSpawnSelf(const char *arg1, const char *arg2, PlatformProcess *out)
{
    out->active = false;
    char exe[PLATFORM_PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0) return false;
    exe[n] = '\0';
    pid_t pid = fork();
    if (pid < 0) return false;
    if (pid == 0) {   // el hijo se convierte en otro Entia
        execl(exe, exe, arg1, arg2, (char *)NULL);
        _exit(127);
    }
    out->pid    = (long)pid;
    out->active = true;
    return true;
}

bool PlatformProcessRunning(PlatformProcess *p)
{
    if (!p->active) return false;
    if (waitpid((pid_t)p->pid, NULL, WNOHANG) == 0) return true;
    p->active = false;   // ya terminó (y queda recogido)
    return false;
}

void PlatformProcessKill(PlatformProcess *p)
{
    if (!PlatformProcessRunning(p)) return;
    kill((pid_t)p->pid, SIGTERM);
    waitpid((pid_t)p->pid, NULL, 0);
    p->active = false;
}

bool PlatformProcessAlive(unsigned pid)
{
    return kill((pid_t)pid, 0) == 0 || errno == EPERM;
}

struct PlatformLock { int fd; char path[PLATFORM_PATH_MAX]; };

PlatformLock *PlatformLockAcquire(const char *path)
{
    int fd = open(path, O_CREAT | O_RDWR, 0644);
    if (fd < 0) return NULL;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) { close(fd); return NULL; }
    PlatformLock *lock = malloc(sizeof *lock);
    if (lock == NULL) { close(fd); return NULL; }
    lock->fd = fd;
    snprintf(lock->path, sizeof lock->path, "%s", path);
    return lock;
}

void PlatformLockRelease(PlatformLock *lock)
{
    if (lock == NULL) return;
    remove(lock->path);
    close(lock->fd);   // al cerrarlo, se suelta el bloqueo
    free(lock);
}

bool PlatformLockIsHeld(const char *path)
{
    int fd = open(path, O_RDWR);
    if (fd < 0) return false;   // no existe: nadie lo tiene
    bool held = flock(fd, LOCK_EX | LOCK_NB) != 0;
    if (!held) flock(fd, LOCK_UN);
    close(fd);
    return held;
}
#endif
