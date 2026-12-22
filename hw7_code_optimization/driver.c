#define _XOPEN_SOURCE 700
#include "driver.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define CREATE_DIR(path) _mkdir(path)
#else
#define CREATE_DIR(path) mkdir(path, 0777)
#endif

static const char *assemblyPath, *diagnosticsPath, *dumpDir;

static _Noreturn void ioError(const char *operation, const char *path) {
    fprintf(stderr, "compiler: %s '%s': %s\n", operation, path, strerror(errno));
    exit(COMPILE_IO_ERROR);
}

static char *copyPath(const char *path) {
    char *copy = malloc(strlen(path) + 1);
    if (!copy) ioError("allocate path for", path);
    return strcpy(copy, path);
}

static int separator(char ch) {
#ifdef _WIN32
    return ch == '/' || ch == '\\';
#else
    return ch == '/';
#endif
}

static char *parentPath(const char *path) {
    char *parent = copyPath(path);
    size_t n = strlen(parent);
    while (n && !separator(parent[n - 1])) --n;
    if (!n) { free(parent); return copyPath("."); }
    parent[n] = '\0';
    return parent;
}

static void ensureDirectory(const char *path) {
    struct stat info;
    if (stat(path, &info) == 0) {
        if ((info.st_mode & S_IFMT) != S_IFDIR) { errno = ENOTDIR; ioError("not a directory", path); }
        return;
    }
    char *dir = copyPath(path);
    size_t n = strlen(dir);
    while (n > 1 && separator(dir[n - 1])) dir[--n] = '\0';
    char *parent = parentPath(dir);
    if (strcmp(parent, dir) == 0 || strcmp(parent, path) == 0) {
        free(parent); free(dir); ioError("cannot create directory", path);
    }
    ensureDirectory(parent);
    if (CREATE_DIR(dir) != 0 && errno != EEXIST) ioError("cannot create directory", dir);
    if (stat(dir, &info) != 0 || (info.st_mode & S_IFMT) != S_IFDIR) {
        errno = ENOTDIR; ioError("not a directory", dir);
    }
    free(parent); free(dir);
}

static char *joinPath(const char *dir, const char *name) {
    char *path = malloc(strlen(dir) + strlen(name) + 2);
    if (!path) ioError("allocate path for", name);
    sprintf(path, "%s/%s", dir, name);
    return path;
}

/* Canonicalize the parent too, so not-yet-created output files can be compared. */
static char *canonicalPath(const char *path) {
#ifdef _WIN32
    return _fullpath(NULL, path, 0);
#else
    char *absolute = realpath(path, NULL);
    if (absolute) return absolute;
    char *parent = parentPath(path);
    absolute = realpath(parent, NULL);
    const char *name = path + strlen(path);
    while (name > path && !separator(name[-1])) --name;
    char *result = absolute ? joinPath(absolute, name) : NULL;
    free(parent); free(absolute);
    return result;
#endif
}

static int sameFile(const char *a, const char *b) {
#ifdef _WIN32
    HANDLE x = CreateFileA(a, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    HANDLE y = CreateFileA(b, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    BY_HANDLE_FILE_INFORMATION xi, yi;
    int equal = x != INVALID_HANDLE_VALUE && y != INVALID_HANDLE_VALUE &&
        GetFileInformationByHandle(x, &xi) && GetFileInformationByHandle(y, &yi) &&
        xi.dwVolumeSerialNumber == yi.dwVolumeSerialNumber &&
        xi.nFileIndexHigh == yi.nFileIndexHigh && xi.nFileIndexLow == yi.nFileIndexLow;
    if (x != INVALID_HANDLE_VALUE) CloseHandle(x);
    if (y != INVALID_HANDLE_VALUE) CloseHandle(y);
#else
    struct stat x, y;
    int equal = stat(a, &x) == 0 && stat(b, &y) == 0 &&
        x.st_dev == y.st_dev && x.st_ino == y.st_ino;
#endif
    if (equal) return 1;
    char *ca = canonicalPath(a), *cb = canonicalPath(b);
#ifdef _WIN32
    equal = ca && cb && _stricmp(ca, cb) == 0;
#else
    equal = ca && cb && strcmp(ca, cb) == 0;
#endif
    free(ca); free(cb);
    return equal;
}

void configureOutputs(const char *input, const char *assembly,
                      const char *diagnostics, const char *dumpDirectory) {
    assemblyPath = assembly; diagnosticsPath = diagnostics; dumpDir = dumpDirectory;
    char *parent = parentPath(assembly);
    ensureDirectory(parent); free(parent);
    parent = parentPath(diagnostics);
    ensureDirectory(parent); free(parent);
    ensureDirectory(dumpDir);

    const char *dumpNames[] = { "lexer.txt", "parser.txt", "symbol.txt", "llvm_ir.txt",
        "mid_end.txt", "CFG.txt", "mem2reg.txt", "isInLoop.txt", "metrics.json", "liveness.json", "regalloc.json" };
    enum { DUMP_COUNT = sizeof(dumpNames) / sizeof(dumpNames[0]), PATH_COUNT = 3 + DUMP_COUNT };
    const char *paths[PATH_COUNT] = { input, assembly, diagnostics };
    for (size_t i = 0; i < DUMP_COUNT; ++i) paths[i + 3] = joinPath(dumpDir, dumpNames[i]);
    for (size_t i = 1; i < PATH_COUNT; ++i) {
        for (size_t j = 0; j < i; ++j) {
            if (sameFile(paths[i], paths[j])) {
                fprintf(stderr, "compiler: input/output paths overlap: '%s' and '%s'\n",
                        paths[j], paths[i]);
                exit(COMPILE_USAGE_ERROR);
            }
        }
    }
    for (size_t i = 3; i < PATH_COUNT; ++i) free((char *) paths[i]);
}

static FILE *openOutput(const char *path) {
    FILE *file = fopen(path, "w");
    if (!file) ioError("cannot write", path);
    return file;
}

FILE *openDump(const char *name) {
    char *path = joinPath(dumpDir, name);
    FILE *file = openOutput(path);
    free(path);
    return file;
}

FILE *openAssembly(void) { return openOutput(assemblyPath); }
FILE *openDiagnostics(void) { return openOutput(diagnosticsPath); }

void closeOutput(FILE *file) {
    int failed = ferror(file);
    if (fclose(file) != 0 || failed) {
        fprintf(stderr, "compiler: failed to write output file\n");
        exit(COMPILE_IO_ERROR);
    }
}

