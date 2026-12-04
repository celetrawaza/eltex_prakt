#define _POSIX_C_SOURCE 200809L
#include "loader.h"
#include <dirent.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

static const char *DIRNAME = ".";
static const char *PREFIX = "lib";
static const char *SUFFIX = ".so";
static void *libhandle = NULL;

void closelib() {
    if (libhandle != NULL) {
        dlclose(libhandle);
        libhandle = NULL;
    }
}

void * getsym(char *name) {
    void* out = NULL;

    DIR *dir;
    struct dirent *entry;
    char path[PATH_MAX];

    dir = opendir(DIRNAME);
    if (dir == NULL) {
        return NULL;
    }

    while ((entry = readdir(dir)) != NULL) {
        // not folders
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        // not lib
        if (strncmp(entry->d_name, PREFIX, strlen(PREFIX)) != 0) {
            continue;
        }
        // not .so
        size_t suflen = strlen(SUFFIX);
        size_t entlen = strlen(entry->d_name);
        if (suflen > entlen) {
            continue;
        }
        if (strncmp(entry->d_name + (entlen - suflen), SUFFIX, strlen(SUFFIX)) != 0) {
            continue;
        }
        // got lib*.so
        snprintf(path, sizeof(path), "%s/%s", DIRNAME, entry->d_name);
        libhandle = dlopen(path, RTLD_LAZY);
        if (libhandle == NULL) {
            continue;
        }
        dlerror();
        char* error;
        void *func;
        func = dlsym(libhandle, name);
        if ((error = dlerror()) != NULL) {
            closelib();
            continue;
        }
        // all good
        out = func;
        goto close_dir;
    }

close_dir:
    if (dir != NULL) closedir(dir);
    return out;
}
