#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/msg.h>

#include "comms/roles.h"

static const int qid_proj_id = 123;

int main(int argc, char *argv[]) {
    // determine role

    int opt;

    if ((opt = getopt(argc, argv, "bp:s:")) == -1) { // already requires value
        return EXIT_FAILURE;
    }
    switch (opt) {
        case 'b':
        case 'p':
        case 's':
            break;
        default:
            return EXIT_FAILURE;
    }

    // handle queue
    key_t qid = ftok(argv[0], qid_proj_id);

    if (qid == -1) {
        perror("ftok");
    }

    printf("argv optind %d = %s\n", optind, optarg);

    if (signal_init() == -1) {
        return 1;
    }
    switch (opt) {
        case 'b':
            role_broker(qid);
            break;
        case 'p':
            role_publisher(qid, optarg);
            break;
        case 's':
            role_subscriber(qid, optarg);
            break;
        default:
            return EXIT_FAILURE;
    }

    return 0;
}
