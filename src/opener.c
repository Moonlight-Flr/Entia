// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "opener.h"
#include "notice.h"
#include "recent.h"
#include "filestate.h"

void OpenQueueAdd(OpenQueue *q, const char *path)
{
    if (q->count < OPEN_QUEUE_MAX && path[0] != '\0')
        snprintf(q->paths[q->count++], PLATFORM_PATH_MAX, "%s", path);
}

void OpenQueueCollect(OpenQueue *q)
{
    if (IsFileDropped()) {
        FilePathList dropped = LoadDroppedFiles();
        for (unsigned i = 0; i < dropped.count; i++) OpenQueueAdd(q, dropped.paths[i]);
        UnloadDroppedFiles(dropped);
    }
    char forwarded[PLATFORM_PATH_MAX];
    while (PlatformInstanceTake(forwarded, sizeof forwarded)) OpenQueueAdd(q, forwarded);
}

static bool IsEntiaPath(const char *path)
{
    const char *ext = ".entia";
    size_t n = strlen(path), e = strlen(ext);
    if (n <= e) return false;
    for (size_t i = 0; i < e; i++)
        if (tolower((unsigned char)path[n - e + i]) != ext[i]) return false;
    return true;
}

typedef enum { OPEN_DONE, OPEN_FULL, OPEN_NOT_ENTIA, OPEN_MISSING, OPEN_FAILED } OpenOutcome;

// Abre 'path' en una pestaña nueva, o en la activa si es una "Sin título" sin tocar. Si ya
// está abierto, solo se va a su pestaña. (Si el archivo está mal, FileStateLoad ya avisa)
static OpenOutcome OpenDiagram(DocTabs *tabs, Recovery *recovery, const char *path)
{
    if (!IsEntiaPath(path))        return OPEN_NOT_ENTIA;
    if (!PlatformFileExists(path)) return OPEN_MISSING;
    int open = DocTabsFindPath(tabs, path);
    if (open >= 0) {
        DocTabsActivate(tabs, open);
        return OPEN_DONE;
    }
    DocTab *current = DocTabsActive(tabs);
    bool    reuse   = DocTabIsPristine(current);
    DocTab *tab     = reuse ? current : DocTabsAdd(tabs, recovery);
    if (tab == NULL) return OPEN_FULL;
    if (FileStateLoad(&tab->file, &tab->doc, path)) {
        DocTabRestart(tab);
        FileStateOpened(&tab->file, &tab->history);
        return OPEN_DONE;
    }
    if (!reuse) DocTabsClose(tabs, tabs->active, recovery);   // no se pudo: fuera la pestaña
    return OPEN_FAILED;
}

// Nombre del archivo sin carpeta (para los avisos)
static const char *FileNameOf(const char *path)
{
    const char *name = path;
    for (const char *p = path; *p; p++) if (*p == '/' || *p == '\\') name = p + 1;
    return name;
}

void OpenQueueProcess(OpenQueue *q, DocTabs *tabs, Recovery *recovery,
                      void (*leaveTab)(void *user), void *user)
{
    int notEntia = 0;
    for (int i = 0; i < q->count; i++) {
        const char *path = q->paths[i];
        leaveTab(user);
        OpenOutcome outcome = OpenDiagram(tabs, recovery, path);
        if (outcome == OPEN_DONE) {
            RecentAdd(path);
        } else if (outcome == OPEN_NOT_ENTIA) {
            notEntia++;
        } else if (outcome == OPEN_MISSING) {
            RecentRemove(path);
            NoticeShow(TOAST_WARNING, "No se encuentra «%.200s»: se ha movido o borrado", FileNameOf(path));
        } else if (outcome == OPEN_FULL) {
            NoticeShow(TOAST_WARNING, "Máximo %d pestañas: cierra alguna para abrir otra", DOC_TABS_MAX);
            break;   // los demás tampoco caben
        }
    }
    if (notEntia > 0) NoticeShow(TOAST_WARNING, "Solo se pueden abrir diagramas de Entia (.entia)");
    q->count = 0;
}
