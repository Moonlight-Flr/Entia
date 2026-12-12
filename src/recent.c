// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <string.h>
#include "recent.h"
#include "platform.h"

static char items[RECENT_MAX][PLATFORM_PATH_MAX];
static int  count;

static bool ListPath(char *out, size_t size)
{
    char dir[PLATFORM_PATH_MAX - 16];
    if (!PlatformDataDirectory(dir, sizeof dir)) return false;
    snprintf(out, size, "%srecientes.txt", dir);
    return true;
}

static void Save(void)
{
    char path[PLATFORM_PATH_MAX];
    if (!ListPath(path, sizeof path)) return;
    FILE *f = PlatformFopen(path, "wb");
    if (f == NULL) return;
    for (int i = 0; i < count; i++) fprintf(f, "%s\n", items[i]);
    fclose(f);
}

static int Find(const char *path)
{
    for (int i = 0; i < count; i++)
        if (PlatformSamePath(items[i], path)) return i;
    return -1;
}

static void RemoveAt(int index)
{
    memmove(items[index], items[index + 1], (size_t)(count - index - 1) * sizeof items[0]);
    count--;
}

void RecentLoad(void)
{
    count = 0;
    char path[PLATFORM_PATH_MAX];
    FILE *f = ListPath(path, sizeof path) ? PlatformFopen(path, "rb") : NULL;
    if (f == NULL) return;
    char line[PLATFORM_PATH_MAX];
    while (count < RECENT_MAX && fgets(line, sizeof line, f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '\0' && Find(line) < 0) snprintf(items[count++], PLATFORM_PATH_MAX, "%s", line);
    }
    fclose(f);
}

int RecentCount(void) { return count; }

const char *RecentGet(int index) { return (index >= 0 && index < count) ? items[index] : ""; }

void RecentAdd(const char *path)
{
    if (path == NULL || path[0] == '\0' || strlen(path) >= PLATFORM_PATH_MAX) return;
    if (Find(path) == 0 && strcmp(items[0], path) == 0) return;   // ya es el primero: nada que guardar
    int at = Find(path);
    if (at >= 0)                 RemoveAt(at);
    else if (count == RECENT_MAX) count--;   // se pierde el más antiguo
    memmove(items[1], items[0], (size_t)count * sizeof items[0]);
    snprintf(items[0], PLATFORM_PATH_MAX, "%s", path);
    count++;
    Save();
}

void RecentRemove(const char *path)
{
    int at = Find(path);
    if (at < 0) return;
    RemoveAt(at);
    Save();
}

void RecentClear(void)
{
    count = 0;
    Save();
}
