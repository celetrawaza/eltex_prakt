#include "roles/client.h"
#include "roles/server.h"
#include "utils/signals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(
            stderr,
            "Usage:\n"
            "  %s -c <IPv4:PORT>\n"
            "  %s -s <IPv4:PORT>\n",
            argv[0],
            argv[0]
        );

        return EXIT_FAILURE;
    }

    if (setup_signals() < 0) {
        perror("setup_signals");
        return EXIT_FAILURE;
    }

    /*
     * Prevent process termination on broken TCP connection.
     * send() will return EPIPE instead.
     */
    signal(SIGPIPE, SIG_IGN);

    if (strcmp(argv[1], "-c") == 0)
        return client_run(argv[2]);

    if (strcmp(argv[1], "-s") == 0)
        return server_run(argv[2]);

    fprintf(stderr, "Unknown mode: %s\n", argv[1]);

    return EXIT_FAILURE;
}