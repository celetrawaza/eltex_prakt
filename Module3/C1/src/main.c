#include "roles/client.h"
#include "roles/server.h"
#include "utils/signals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

int main(int argc, char *argv[])
{
    if (argc < 4) {
        fprintf(
            stderr,
            "Usage:\n"
            "  %s -c <IPv4> <PORT> <Server IPv4> <Server PORT>\n"
            "  %s -s <IPv4> <PORT>\n",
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
     * Prevent process termination on broken connection.
     * send() will return EPIPE instead.
     */
    signal(SIGPIPE, SIG_IGN);
    uint16_t port;
    sscanf(argv[3], "%hu", &port);

    if (strcmp(argv[1], "-c") == 0) {
        if (argc < 6) return EXIT_FAILURE;
        const char* peer_address = argv[4];
        uint16_t peer_port;
        sscanf(argv[5], "%hu", &peer_port);
        return client_run(argv[2], port, peer_address, peer_port);
    }

    if (strcmp(argv[1], "-s") == 0)
        return server_run(argv[2], port);

    fprintf(stderr, "Unknown mode: %s\n", argv[1]);

    return EXIT_FAILURE;
}