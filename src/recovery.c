#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "recovery.h"
#include "docfile.h"
#include "platform.h"

#define MAX_ORPHANS 16

// Nombres:  copia-<proceso>-<hora>.entia  (la copia)
//           copia-<proceso>-<hora>.enuso  (la marca de "en uso" de esa sesión)

static void LockPathFor(const char *backupPath, char *out, size_t size)
{
    snprintf(out, size, "%s", backupPath);
    size_t n = strlen(out);
    if (n > 6 && strcmp(out + n - 6, ".entia") == 0) out[n - 6] = '\0';
    n = strlen(out);
    snprintf(out + n, size - n, ".enuso");
}

void RecoveryInit(Recovery *r)
{
    memset(r, 0, sizeof *r);
    r->backedState = -1;

    char base[PLATFORM_PATH_MAX - 160];   // margen para "recuperacion\copia-...entia"
    if (!PlatformDataDirectory(base, sizeof base)) return;
    snprintf(r->folder, sizeof r->folder, "%srecuperacion", base);
    if (!PlatformMakeDirectory(r->folder)) return;
    size_t n = strlen(r->folder);
    snprintf(r->folder + n, sizeof r->folder - n, "%c", base[strlen(base) - 1]);   // mismo separador

    unsigned long stamp = (unsigned long)time(NULL);
    snprintf(r->backupPath, sizeof r->backupPath, "%scopia-%u-%lu.entia", r->folder, PlatformProcessId(), stamp);

    char lockPath[PLATFORM_PATH_MAX];
    LockPathFor(r->backupPath, lockPath, sizeof lockPath);
    r->lock  = PlatformLockAcquire(lockPath);
    r->ready = (r->lock != NULL);
}

// ---------- Copias de sesiones que terminaron mal ----------

typedef struct {
    const Recovery *r;
    char  names[MAX_ORPHANS][256];
    unsigned long stamps[MAX_ORPHANS];
    int   count;
} OrphanList;

static void VisitBackup(const char *name, void *user)
{
    OrphanList *list = user;
    if (list->count == MAX_ORPHANS || strncmp(name, "copia-", 6) != 0) return;

    char path[PLATFORM_PATH_MAX + 256], lockPath[PLATFORM_PATH_MAX + 256];
    snprintf(path, sizeof path, "%s%s", list->r->folder, name);
    if (strcmp(path, list->r->backupPath) == 0) return;        // la de esta sesión
    LockPathFor(path, lockPath, sizeof lockPath);
    if (PlatformLockIsHeld(lockPath)) return;                  // de otro Entia abierto ahora

    unsigned pid = 0;
    unsigned long stamp = 0;
    sscanf(name, "copia-%u-%lu", &pid, &stamp);
    snprintf(list->names[list->count], sizeof list->names[0], "%s", name);
    list->stamps[list->count] = stamp;
    list->count++;
}

// Nombre para mostrar de una copia: el de su archivo original o "Sin título"
static void DisplayName(const char *origin, char *out, size_t size)
{
    if (origin[0] == '\0') { snprintf(out, size, "Sin título"); return; }
    const char *name = origin;
    for (const char *p = origin; *p; p++) if (*p == '/' || *p == '\\') name = p + 1;
    snprintf(out, size, "%s", name);
    size_t n = strlen(out);
    if (n > 6 && strcmp(out + n - 6, ".entia") == 0) out[n - 6] = '\0';
}

// Borra una copia y su marca de "en uso" (en Linux la marca de una sesión que terminó de
// golpe se queda en la carpeta; en Windows el sistema ya la borra solo)
static void DeleteBackupFiles(const char *path)
{
    char lockPath[PLATFORM_PATH_MAX + 256];
    LockPathFor(path, lockPath, sizeof lockPath);
    PlatformDeleteFile(path);
    PlatformDeleteFile(lockPath);
}

// Marcas de "en uso" que ya nadie usa y no tienen copia (sesiones cerradas de golpe sin
// cambios pendientes): se borran para no acumular archivos
static void VisitStaleLock(const char *name, void *user)
{
    const Recovery *r = user;
    char lockPath[PLATFORM_PATH_MAX + 256], backup[PLATFORM_PATH_MAX + 256];
    snprintf(lockPath, sizeof lockPath, "%s%s", r->folder, name);
    if (PlatformLockIsHeld(lockPath)) return;
    snprintf(backup, sizeof backup, "%s", lockPath);
    size_t n = strlen(backup);
    if (n > 6) snprintf(backup + n - 6, sizeof backup - (n - 6), ".entia");
    FILE *f = PlatformFopen(backup, "rb");
    if (f != NULL) { fclose(f); return; }   // tiene copia: se ofrecerá
    PlatformDeleteFile(lockPath);
}

bool RecoveryOffer(Recovery *r, Document *doc, char *origin, int originSize)
{
    if (!r->ready) return false;

    PlatformListFiles(r->folder, ".enuso", VisitStaleLock, r);

    OrphanList list;
    memset(&list, 0, sizeof list);
    list.r = r;
    PlatformListFiles(r->folder, ".entia", VisitBackup, &list);

    // Primero la más reciente
    for (int i = 0; i < list.count; i++)
        for (int j = i + 1; j < list.count; j++)
            if (list.stamps[j] > list.stamps[i]) {
                char tmp[256];
                unsigned long ts = list.stamps[i];
                memcpy(tmp, list.names[i], sizeof tmp);
                memcpy(list.names[i], list.names[j], sizeof tmp);
                memcpy(list.names[j], tmp, sizeof tmp);
                list.stamps[i] = list.stamps[j];
                list.stamps[j] = ts;
            }

    for (int i = 0; i < list.count; i++) {
        char path[PLATFORM_PATH_MAX + 256], from[PLATFORM_PATH_MAX], name[PLATFORM_PATH_MAX], when[64], message[PLATFORM_PATH_MAX + 400];
        snprintf(path, sizeof path, "%s%s", r->folder, list.names[i]);
        DocFileReadOrigin(path, from, sizeof from);
        DisplayName(from, name, sizeof name);

        time_t t = (time_t)list.stamps[i];
        struct tm *local = localtime(&t);
        if (local != NULL) strftime(when, sizeof when, "%d/%m/%Y, %H:%M", local);
        else               snprintf(when, sizeof when, "una sesión anterior");

        snprintf(message, sizeof message,
                 "Entia no se cerró correctamente y hay cambios sin guardar de «%s» "
                 "(sesión abierta el %s).\n\n¿Quieres recuperarlos?\n\n"
                 "Si eliges No, esta copia se borrará.", name, when);

        if (PlatformAskYesNo(message)) {
            char error[256];
            if (DocFileLoad(doc, path, error, sizeof error)) {
                snprintf(origin, (size_t)originSize, "%s", from);
                DeleteBackupFiles(path);    // ya está en memoria; la copia nueva se hará sola
                return true;                // las demás (si las hay) se ofrecerán la próxima vez
            }
            char problem[600];
            snprintf(problem, sizeof problem, "No se ha podido recuperar la copia:\n%s", error);
            PlatformShowError(problem);
        } else {
            DeleteBackupFiles(path);
        }
    }
    return false;
}

// ---------- Durante la sesión ----------

static void RemoveBackup(Recovery *r)
{
    if (!r->hasBackup) return;
    PlatformDeleteFile(r->backupPath);
    r->hasBackup   = false;
    r->backedState = -1;
}

void RecoveryUpdate(Recovery *r, const Document *doc, const History *history, const FileState *file)
{
    if (!r->ready) return;

    // Sin cambios sin guardar: no hace falta copia
    if (!FileStateIsDirty(file, history)) { RemoveBackup(r); return; }

    // Con cambios: una copia nueva cada vez que el historial apunta un cambio
    int state = HistoryStateId(history);
    if (r->hasBackup && state == r->backedState) return;
    if (DocFileSaveRecovery(doc, r->backupPath, file->path)) {
        r->hasBackup   = true;
        r->backedState = state;
    }
}

void RecoveryShutdown(Recovery *r)
{
    RemoveBackup(r);
    PlatformLockRelease(r->lock);
    r->lock  = NULL;
    r->ready = false;
}
