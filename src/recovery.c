// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "recovery.h"
#include "docfile.h"
#include "platform.h"

#define MAX_ORPHANS 16

// (Nombres de los archivos: ver recovery.h. Las copias de versiones anteriores de Entia no
// llevan "-<n>": también se reconocen)

// Marca de "en uso" de la sesión a la que pertenece una copia: copia-<proceso>-<hora>.enuso
static void LockPathFor(const char *folder, const char *copyName, char *out, size_t size)
{
    unsigned      pid   = 0;
    unsigned long stamp = 0;
    sscanf(copyName, "copia-%u-%lu", &pid, &stamp);
    snprintf(out, size, "%scopia-%u-%lu.enuso", folder, pid, stamp);
}

void RecoveryInit(Recovery *r)
{
    memset(r, 0, sizeof *r);

    char base[PLATFORM_PATH_MAX - 160];   // margen para "recuperacion\copia-...entia"
    if (!PlatformDataDirectory(base, sizeof base)) return;
    snprintf(r->folder, sizeof r->folder, "%srecuperacion", base);
    if (!PlatformMakeDirectory(r->folder)) return;
    size_t n = strlen(r->folder);
    snprintf(r->folder + n, sizeof r->folder - n, "%c", base[strlen(base) - 1]);   // mismo separador

    unsigned long stamp = (unsigned long)time(NULL);
    snprintf(r->base, sizeof r->base, "%scopia-%u-%lu", r->folder, PlatformProcessId(), stamp);

    char lockPath[PLATFORM_PATH_MAX + 8];
    snprintf(lockPath, sizeof lockPath, "%s.enuso", r->base);
    r->lock  = PlatformLockAcquire(lockPath);
    r->ready = (r->lock != NULL);
}

void RecoveryCopyInit(Recovery *r, RecoveryCopy *copy)
{
    memset(copy, 0, sizeof *copy);
    copy->backedState = -1;
    if (r->ready) snprintf(copy->path, sizeof copy->path, "%.*s-%d.entia",
                           (int)(sizeof copy->path - 16), r->base, r->nextCopy++);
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

    char lockPath[PLATFORM_PATH_MAX + 256];
    LockPathFor(list->r->folder, name, lockPath, sizeof lockPath);
    if (PlatformLockIsHeld(lockPath)) return;   // de esta sesión o de otro Entia abierto ahora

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

// Marcas de "en uso" que ya nadie usa (sesiones que terminaron de golpe; en Linux la marca se
// queda en la carpeta, en Windows el sistema ya la borra solo): se borran para no acumular
// archivos. Sus copias, si las hay, se siguen reconociendo como huérfanas sin ellas
static void VisitStaleLock(const char *name, void *user)
{
    const Recovery *r = user;
    char lockPath[PLATFORM_PATH_MAX + 256];
    snprintf(lockPath, sizeof lockPath, "%s%s", r->folder, name);
    if (!PlatformLockIsHeld(lockPath)) PlatformDeleteFile(lockPath);
}

int RecoveryOffer(Recovery *r, bool (*open)(const char *copyPath, const char *origin, void *user), void *user)
{
    if (!r->ready) return 0;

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

    int recovered = 0;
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

        if (!PlatformAskYesNo(message)) { PlatformDeleteFile(path); continue; }
        if (open(path, from, user)) {
            PlatformDeleteFile(path);   // ya está en una pestaña; su copia nueva se hará sola
            recovered++;
        }
    }
    return recovered;
}

// ---------- Durante la sesión ----------

void RecoveryCopyRemove(RecoveryCopy *copy)
{
    if (!copy->hasBackup) return;
    PlatformDeleteFile(copy->path);
    copy->hasBackup   = false;
    copy->backedState = -1;
}

void RecoveryUpdate(Recovery *r, RecoveryCopy *copy, const Document *doc, const History *history,
                    const FileState *file)
{
    if (!r->ready || copy->path[0] == '\0') return;

    // Sin cambios sin guardar: no hace falta copia
    if (!FileStateIsDirty(file, history)) { RecoveryCopyRemove(copy); return; }

    // Con cambios: una copia nueva cada vez que el historial apunta un cambio
    int state = HistoryStateId(history);
    if (copy->hasBackup && state == copy->backedState) return;
    if (DocFileSaveRecovery(doc, copy->path, file->path)) {
        copy->hasBackup   = true;
        copy->backedState = state;
    }
}

void RecoveryShutdown(Recovery *r)
{
    PlatformLockRelease(r->lock);
    r->lock  = NULL;
    r->ready = false;
}
