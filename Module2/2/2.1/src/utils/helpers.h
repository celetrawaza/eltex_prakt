#ifndef INC_2_1_HELPERS_H
#define INC_2_1_HELPERS_H

#include <stddef.h>

#define IS_EMPTY(s) ((s) == NULL || (s)[0] == 0)
#define FREE_NULLABLE(p) \
    do { \
        if ((p) != NULL) { \
            free(p); \
            (p) = NULL; \
        } \
    } while(0)
// #define S_OR_BLANK(s) ((IS_EMPTY(s)) ? "" : (s))

#endif //INC_2_1_HELPERS_H
