#include "utils/io.h"

#include "tests.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int test_multiprint() {
    char *buf = NULL;
    size_t size = 0;

    FILE *stream = open_memstream(&buf, &size);
    if (stream == NULL) return 1;

    multiprint(stream, ", ", 3,
        "Hello",
        "World",
        "!"
    );

    fclose(stream);

    assert(0 == strcmp(buf, "Hello, World, !"));

    free(buf);

    return 0;
}

int test_readline() {
    char *string = NULL;
    size_t n;

    char *input = "     Hello world!   \t  \r\n";
    char *target = "Hello world!";

    FILE *stream = fmemopen(input, strlen(input), "r");
    if (stream == NULL) {
        perror("Failed to open buffer as file");
        return 1;
    }

    readline(&string, &n, stream);
    assert(0==strcmp(string, target));

    free(string);
    fclose(stream);
}
