#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    char *suite = argv[1];

    dlerror();

    int (*tests)(void);
    *(void **) (&tests) = dlsym(RTLD_DEFAULT, suite);

    char *error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Could not find symbol: %s\n", error);
        return 1;
    }

    printf("Test suite: %s\n", suite);

    assert(0==tests());

    return 0;
}
