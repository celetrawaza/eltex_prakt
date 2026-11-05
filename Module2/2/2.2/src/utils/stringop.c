#include "stringop.h"

#include <string.h>

static const char *SEPARATORS = " \n\t\r";

char * tokenize(char *str) {
    return strtok(str, SEPARATORS);
}
