#include "client.h"

#include "comms/net.h"
#include "utils/signals.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <sys/select.h>

#define INPUT_SIZE 1024

static struct sockaddr_in peer_addr;
static int socket_fd = -1;

static void cleanup(void)
{
    if (socket_fd >= 0) {
        close(socket_fd);
        socket_fd = -1;
    }
}

static int process_input(char *input)
{
    input[strcspn(input, "\n")] = '\0';

    if (strcmp(input, "/quit") == 0) {
        send_message(peer_addr, MSG_QUIT, NULL, 0);
        return 1;
    }

    if (send_message(
        peer_addr,
        MSG_TEXT,
        input,
        (uint32_t)strlen(input)
    ) < 0) {
        perror("send message");
        return -1;
    }

    return 0;
}

static int receive_message(void)
{
    char buffer[MAX_MESSAGE_SIZE];
    uint8_t type;
    uint32_t length;

    struct sockaddr_in other;
    int got = recv_message(
        &other,
        &type,
        buffer,
        &length
    );

    if (got == -2) return -2;

    if (got < 0) {
        if (errno != 0)
            perror("recv message");

        return -1;
    }

    switch (type) {
        case MSG_TEXT:
            printf("\n[SERVER MESSAGE] ");
            fprintf(stdout, "%.*s", length, buffer);
            // fwrite(buffer, 1, length, stdout);
            printf("\n");
            break;

        case MSG_QUIT:
            printf("Server requested disconnection\n");
            return -1;

        default:
            fprintf(stderr, "Unknown message type: %u\n", type);
            return -1;
    }

    fflush(stdout);

    return 0;
}

int client_run(const char *address, uint16_t port, const char *peer_address, uint16_t peer_port)
{
    int result = EXIT_FAILURE;

    fprintf(stderr, "Using peer address %s len %ld\n", address, strlen(address));
    socket_fd = create_socket(address, port);

    fprintf(stderr, "Parsing peer: %s %hu\n", peer_address, peer_port);
    parse_peer(&peer_addr, peer_address, peer_port);
    fprintf(stderr, "Parsed peer: %X %hu\n", peer_addr.sin_addr.s_addr, ntohs(peer_addr.sin_port));

    if (socket_fd < 0)
        goto cleanup;

    printf("Connected to %s\n", address);
    printf("Commands: /quit, /file <path>\n");

    while (keep_running) {
        fd_set readfds;

        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(socket_fd, &readfds);

        int max_fd = socket_fd > STDIN_FILENO
            ? socket_fd
            : STDIN_FILENO;

        int ready = select(
            max_fd + 1,
            &readfds,
            NULL,
            NULL,
            NULL
        );

        if (ready < 0) {
            if (errno == EINTR)
                continue;

            perror("select");
            break;
        }

        if (!keep_running)
            break;

        // fprintf(stderr, "Received input\n");

        if (FD_ISSET(socket_fd, &readfds)) {
            int got = receive_message();
            if (got == -2) continue;
            if (got < 0)
                break;
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            fprintf(stderr, "Parsing user input\n");
            char input[INPUT_SIZE];

            if (!fgets(input, sizeof(input), stdin)) {
                if (feof(stdin))
                    break;

                if (errno == EINTR) {
                    clearerr(stdin); // todo review
                    continue;
                }

                perror("fgets");
                break;
            }

            int status = process_input(input);

            if (status != 0)
                break;
        }
    }

    result = EXIT_SUCCESS;

cleanup:
    cleanup();

    return result;
}