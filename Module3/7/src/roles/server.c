#include "server.h"

#include "comms/net.h"
#include "comms/protocol.h"
#include "utils/signals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <poll.h>
#include <sys/socket.h>

#define MAX_CLIENTS 32
#define INPUT_SIZE 256

typedef struct {
    int fd;
    unsigned int id;
} Client;

static int server_fd = -1;

static Client *clients[MAX_CLIENTS];

static unsigned int next_client_id = 1;

static void close_client(Client *client)
{
    if (!client)
        return;

    printf(
        "Client %u disconnected (fd=%d)\n",
        client->id,
        client->fd
    );

    close(client->fd);

    free(client);
}

static void cleanup_clients(void)
{
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i]) {
            close_client(clients[i]);
            clients[i] = NULL;
        }
    }
}

static void cleanup(void)
{
    cleanup_clients();

    if (server_fd >= 0) {
        close(server_fd);
        server_fd = -1;
    }
}

static int add_client(int fd)
{
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] == NULL) {
            Client *client = malloc(sizeof(Client));

            if (!client)
                return -1;

            client->fd = fd;
            client->id = next_client_id++;

            clients[i] = client;

            printf(
                "New client %u connected (fd=%d)\n",
                client->id,
                fd
            );

            return 0;
        }
    }

    return -1;
}

static void remove_client(size_t index)
{
    if (index >= MAX_CLIENTS || !clients[index])
        return;

    close_client(clients[index]);
    clients[index] = NULL;
}

static void broadcast_message(
    size_t sender_index,
    uint8_t type,
    const void *data,
    uint32_t length
)
{
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        if (!clients[i] || i == sender_index)
            continue;

        if (send_message(
            clients[i]->fd,
            type,
            data,
            length
        ) < 0) {
            perror("broadcast send");

            remove_client(i);
        }
    }
}

static int accept_client(void)
{
    int client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0) {
        if (errno == EINTR)
            return 0;

        perror("accept");
        return -1;
    }

    if (add_client(client_fd) < 0) {
        fprintf(stderr, "Maximum number of clients reached\n");
        close(client_fd);
    }

    return 0;
}

static int handle_client(size_t index)
{
    char buffer[MAX_MESSAGE_SIZE];

    uint8_t type;
    uint32_t length;

    Client *client = clients[index];

    if (recv_message(
        client->fd,
        &type,
        buffer,
        &length
    ) < 0) {
        if (errno != 0)
            perror("recv client");

        remove_client(index);
        return 0;
    }

    if (type == MSG_QUIT) {
        remove_client(index);
        return 0;
    }

    if (type != MSG_TEXT && type != MSG_FILE) {
        fprintf(stderr, "Unknown message type: %u\n", type);
        remove_client(index);
        return 0;
    }

    printf(
        "Received message from client %u (%u bytes)\n",
        client->id,
        length
    );

    broadcast_message(index, type, buffer, length);

    return 0;
}

static void process_console_input(void)
{
    char input[INPUT_SIZE];

    if (!fgets(input, sizeof(input), stdin)) {
        if (feof(stdin)) {
            keep_running = 0;
            return;
        }

        if (errno == EINTR) {
            clearerr(stdin); // todo review
            return;
        }

        perror("fgets");
        keep_running = 0;
        return;
    }

    input[strcspn(input, "\n")] = '\0';

    if (strcmp(input, "/quit") == 0)
        keep_running = 0;
}

static int server_loop(void)
{
    struct pollfd pollfds[MAX_CLIENTS + 2];

    while (keep_running) {
        nfds_t count = 0;

        pollfds[count++] = (struct pollfd) {
            .fd = STDIN_FILENO,
            .events = POLLIN
        };

        pollfds[count++] = (struct pollfd) {
            .fd = server_fd,
            .events = POLLIN
        };

        for (size_t i = 0; i < MAX_CLIENTS; i++) {
            if (!clients[i])
                continue;

            pollfds[count++] = (struct pollfd) {
                .fd = clients[i]->fd,
                .events = POLLIN
            };
        }

        int ready = poll(pollfds, count, -1);

        if (ready < 0) {
            if (errno == EINTR)
                continue;

            perror("poll");
            return -1;
        }

        if (!keep_running)
            break;

        /*
         * Standard input.
         */
        if (pollfds[0].revents & (POLLIN | POLLHUP)) {
            process_console_input();
        }

        if (!keep_running)
            break;

        /*
         * New connection.
         */
        if (pollfds[1].revents & POLLIN) {
            if (accept_client() < 0)
                return -1;
        }

        /*
         * Existing clients.
         *
         * We use the descriptor from pollfds rather than
         * relying on a fixed client index, because clients
         * may have been removed during processing.
         */
        for (nfds_t p = 2; p < count; p++) {
            short events = pollfds[p].revents;

            if (!events)
                continue;

            int fd = pollfds[p].fd;

            size_t index;

            for (index = 0; index < MAX_CLIENTS; index++) {
                if (clients[index] && clients[index]->fd == fd)
                    break;
            }

            if (index == MAX_CLIENTS)
                continue;

            if (events & POLLNVAL) {
                fprintf(stderr, "Invalid client descriptor: %d\n", fd);
                remove_client(index);
                continue;
            }

            if (events & POLLERR) {
                fprintf(stderr, "Client socket error: %d\n", fd);
                remove_client(index);
                continue;
            }

            if (events & (POLLIN | POLLHUP)) {
                handle_client(index);
            }
        }
    }

    return 0;
}

int server_run(const char *address)
{
    int result = EXIT_FAILURE;

    server_fd = create_server_socket(address);

    if (server_fd < 0)
        goto cleanup;

    printf("Server listening on %s\n", address);
    printf("Enter /quit to stop the server\n");

    if (server_loop() == 0)
        result = EXIT_SUCCESS;

cleanup:
    cleanup();

    return result;
}