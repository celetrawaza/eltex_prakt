#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/stringop.h"
#include "tests.h"

#include <assert.h>

int test_trim() {
    char *string = "  \n \r \t  Hello world!   \n \r \t ";
    char *in = strdup(string);
    trim(in, strlen(in));
    assert(0==strcmp(in, "Hello world!"));
    free(in);
    return 0;
}

// int tests_stringop() {
//     assert(0 == test_trim());
//     return 0;
// }
