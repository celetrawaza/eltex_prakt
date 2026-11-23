#include "stringop.h"

#include <ctype.h>

size_t trim(char *string, size_t size) {
    while (size > 0) {
        if (!isspace(string[size-1])) break;
        string[size-1] = '\0';
        size--;
    }
    int offset = 0;
    for (; offset < size && isspace(string[offset]); offset++);
    for (int target = 0; target <= size-offset; target++) {
        string[target] = string[offset+target];
    }
    return size-offset;
}
