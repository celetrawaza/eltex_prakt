
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <getopt.h>

#include "comms/roles.h"

static const int proj_id = 123;

int main(int argc, char *argv[]) {
#ifdef USE_POSIX
    fprintf(stderr, "Compiled with POSIX calls\n");
#else
    fprintf(stderr, "Compiled with SystemV calls\n");
#endif

    srand(time(NULL));

    // determine role

    int opt;

    if ((opt = getopt(argc, argv, "pc")) == -1) { // already requires value
        return EXIT_FAILURE;
    }
    switch (opt) {
        case 'p':
        case 'c':
            break;
        default:
            return EXIT_FAILURE;
    }

    union ipc_id id;

#ifdef USE_POSIX
    id.name = "/sem_demo";
#else
    key_t key = ftok(argv[0], proj_id);
    if (key == -1) {
        perror("ftok");
    }
    id.key = key;
#endif

    signal_init();

    switch (opt) {
        case 'p':
            producer(id);
            break;
        case 'c':
            consumer(id);
            break;
        default:
            return EXIT_FAILURE;
    }

    return 0;
}
