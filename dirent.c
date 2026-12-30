// SPDX-License-Identifier: MIT
// libpkgconf only consumes d_name. Keep each snapshot local to its DIR.
#include <dirent.h>
#include <errno.h>
#include <os_api.h>
#include <stdlib.h>
#include <string.h>

struct __dirstream {
    struct dirent entry;
    unsigned next, count;
    char names[][256];
};

DIR *opendir(const char *path)
{
    for (unsigned capacity = 16; capacity <= 1024; capacity *= 2) {
        DIR *dir = calloc(1, sizeof *dir + capacity * sizeof dir->names[0]);
        if (!dir) return NULL;
        int n = efi64dos_syscall(SYS_LIST_NAMES, (uintptr_t)path, (uintptr_t)dir->names, capacity);
        if (n < 0) {
            int error = efi64dos_syscall(SYS_ERROR, 0, 0, 0);
            free(dir);
            errno = error ? error : EIO;
            return NULL;
        }
        if ((unsigned)n < capacity) {
            dir->count = n;
            return dir;
        }
        free(dir);
    }
    errno = EOVERFLOW;
    return NULL;
}

struct dirent *readdir(DIR *dir)
{
    if (dir->next == dir->count) return NULL;
    struct dirent *entry = &dir->entry;
    memcpy(entry->d_name, dir->names[dir->next++], sizeof entry->d_name);
    entry->d_reclen = sizeof *entry;
    entry->d_off = dir->next;
    entry->d_type = DT_UNKNOWN;
    return entry;
}

int closedir(DIR *dir)
{
    free(dir);
    return 0;
}
