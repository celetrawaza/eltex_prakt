#include "client.h"

#include "comms/net.h"
#include "comms/protocol.h"
#include "utils/signals.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <sys/select.h>

#define INPUT_SIZE 1024

static int socket_fd = -1;

static void cleanup(void)
{
    if (socket_fd >= 0) {
        close(socket_fd);
        socket_fd = -1;
    }
}

static int send_file(const char *path)
{
    int file = open(path, O_RDONLY);

    if (file < 0) {
        perror("open");
        return 0;
    }

    unsigned char buffer[MAX_MESSAGE_SIZE];

    printf("Sending file: %s\n", path);

    while (keep_running) {
        ssize_t count = read(
            file,
            buffer,
            sizeof(buffer)
        );

        if (count > 0) {
            if (send_message(
                socket_fd,
                MSG_FILE,
                buffer,
                (uint32_t)count
            ) < 0) {
                perror("send file");
                close(file);
                return -1;
            }
        }

        if (count < sizeof(buffer)) {
            if (count < 0) {
                perror("read");
                close(file);
                return 0;
            }

            break;
        }
    }

    close(file);

    printf("File sent: %s\n", path);

    return 0;
}

static int process_input(char *input)
{
    input[strcspn(input, "\n")] = '\0';

    if (strcmp(input, "/quit") == 0) {
        send_message(socket_fd, MSG_QUIT, NULL, 0);
        return 1;
    }

    if (strncmp(input, "/file ", 6) == 0) {
        const char *path = input + 6;

        if (*path == '\0') {
            fprintf(stderr, "File path is empty\n");
            return 0;
        }

        return send_file(path);
    }

    if (send_message(
        socket_fd,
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

    if (recv_message(
        socket_fd,
        &type,
        buffer,
        &length
    ) < 0) {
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

        case MSG_FILE:
            printf("\n[SERVER FILE]\n");
            // fwrite(buffer, 1, length, stdout);
            fprintf(stdout, "%.*s", length, buffer);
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

int client_run(const char *address)
{
    int result = EXIT_FAILURE;

    socket_fd = create_client_socket(address);

    if (socket_fd < 0)
        goto cleanup;

    printf("Connected to %s\n", address);
    printf("Commands: /quit, /file <path>\n");

    fd_set master;
    FD_ZERO(&master);
    fd_set readfds;
    // FD_ZERO(&readfds); // not needed

    FD_SET(STDIN_FILENO, &master);
    FD_SET(socket_fd, &master);

    int max_fd = socket_fd > STDIN_FILENO ? socket_fd : STDIN_FILENO; // max()

    while (keep_running) {
        readfds = master;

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

        if (FD_ISSET(socket_fd, &readfds)) {
            if (receive_message() < 0)
                break;
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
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