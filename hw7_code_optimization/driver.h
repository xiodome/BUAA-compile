#ifndef COMPILER_DRIVER_H
#define COMPILER_DRIVER_H

#include <stdio.h>

/* Public driver exit statuses. */
enum { COMPILE_OK = 0, COMPILE_SOURCE_ERROR = 1, COMPILE_USAGE_ERROR = 2,
       COMPILE_IO_ERROR = 3, COMPILE_INTERNAL_ERROR = 4 };

void configureOutputs(const char *input, const char *assembly,
                      const char *diagnostics, const char *dumpDirectory);
FILE *openDump(const char *name);
FILE *openAssembly(void);
FILE *openDiagnostics(void);
void closeOutput(FILE *file);
_Noreturn void sourceError(int line, const char *message);
_Noreturn void parserError(const char *message);

#endif
