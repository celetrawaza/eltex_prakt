#ifndef INC_3_1_UTILITY_H
#define INC_3_1_UTILITY_H

#include <stdio.h>

// ------------------------------------------------------------
// Debug output
// ------------------------------------------------------------

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)
#define AT ":" TOSTRING(__LINE__)

#define DBG(...) fprintf(stderr, "[DEBUG " AT "] " __VA_ARGS__)

#define ERROR(...) fprintf(stderr, "[ERROR " AT "] " __VA_ARGS__)

#endif //INC_3_1_UTILITY_H
