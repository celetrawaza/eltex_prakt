#include "io.h"

#include <ctype.h>
#include <stdarg.h>

#include "helpers.h"
#include "stringop.h"

size_t readline(char **lineptr, size_t *n, FILE *stream) {
    size_t size = getline(lineptr, n, stream);
    if (size <= 0) return size;
    size = trim(*lineptr, size);
    return size;
}

void multiprint(FILE* output, char *separator, int count, ...) {
    va_list args;
    va_start(args, count);
    int written = 0;
    for (int i = 0; i < count; i++) {
        char* string = va_arg(args, char*);
        if (IS_EMPTY(string)) {
            continue;
        }
        if (written) fprintf(output, "%s", separator);
        fprintf(output, "%s", string);
        written = 1;
    }
    va_end(args);
}
