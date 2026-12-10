#include <stdio.h>
#include <string.h>
#include "filestate.h"
#include "docfile.h"

void FileStateReset(FileState *fs, const History *history)
{
    fs->path[0]    = '\0';
    fs->savedState = HistoryStateId(history);
}

void FileStateName(const FileState *fs, char *out, size_t size)
{
    if (fs->path[0] == '\0') { snprintf(out, size, "Sin título"); return; }

    // Lo que va detrás de la última barra (\ o /)
    const char *name = fs->path;
    for (const char *p = fs->path; *p; p++)
        if (*p == '/' || *p == '\\') name = p + 1;
    snprintf(out, size, "%s", name);

    // Sin la extensión .entia
    size_t n = strlen(out);
    if (n > 6 && strcmp(out + n - 6, ".entia") == 0) out[n - 6] = '\0';
}

bool FileStateIsDirty(const FileState *fs, const History *history)
{
    return HistoryStateId(history) != fs->savedState;
}

bool FileStateSave(FileState *fs, const Document *doc, const History *history, bool askPath)
{
    char path[PLATFORM_PATH_MAX];
    if (askPath || fs->path[0] == '\0') {
        char suggested[PLATFORM_PATH_MAX];
        if (fs->path[0] != '\0') snprintf(suggested, sizeof suggested, "%s", fs->path);
        else                     snprintf(suggested, sizeof suggested, "Diagrama.entia");
        if (!PlatformSaveDialog("Guardar diagrama", "entia", "Diagramas de Entia", suggested, path, sizeof path))
            return false;   // cancelado
    } else {
        snprintf(path, sizeof path, "%s", fs->path);
    }

    if (!DocFileSave(doc, path)) {
        char message[PLATFORM_PATH_MAX + 200];
        snprintf(message, sizeof message,
                 "No se ha podido guardar el archivo:\n%s\n\n"
                 "Comprueba que la carpeta existe y que el archivo no está abierto en otro programa.", path);
        PlatformShowError(message);
        return false;
    }
    snprintf(fs->path, sizeof fs->path, "%s", path);
    fs->savedState = HistoryStateId(history);
    return true;
}

bool FileStateConfirmDiscard(FileState *fs, const Document *doc, const History *history)
{
    if (!FileStateIsDirty(fs, history)) return true;

    char name[256];
    FileStateName(fs, name, sizeof name);
    switch (PlatformAskSaveChanges(name)) {
        case ASK_SAVE:    return FileStateSave(fs, doc, history, false);
        case ASK_DISCARD: return true;
        default:          return false;
    }
}

bool FileStateOpen(FileState *fs, Document *doc)
{
    char path[PLATFORM_PATH_MAX], error[256];
    if (!PlatformOpenDialog(path, sizeof path)) return false;

    if (!DocFileLoad(doc, path, error, sizeof error)) {
        char message[PLATFORM_PATH_MAX + 400];
        snprintf(message, sizeof message, "No se ha podido abrir el diagrama:\n%s\n\n%s", path, error);
        PlatformShowError(message);
        return false;
    }
    snprintf(fs->path, sizeof fs->path, "%s", path);
    return true;
}

void FileStateOpened(FileState *fs, const History *history)
{
    fs->savedState = HistoryStateId(history);
}

void FileStateSuggestPath(const FileState *fs, const char *ext, char *out, size_t size)
{
    if (fs->path[0] == '\0') { snprintf(out, size, "Diagrama.%s", ext); return; }
    snprintf(out, size, "%s", fs->path);
    size_t n = strlen(out);
    if (n > 6 && strcmp(out + n - 6, ".entia") == 0) out[n - 6] = '\0';
    n = strlen(out);
    snprintf(out + n, size - n, ".%s", ext);
}
