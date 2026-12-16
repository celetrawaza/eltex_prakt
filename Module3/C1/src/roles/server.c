#include "server.h"

#include "comms/net.h"
#include "utils/signals.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>
#include <arpa/inet.h>

#include "utils/debug.h"

#define MAX_CLIENTS 32
#define INPUT_SIZE 256

typedef struct {
    struct sockaddr_in peer_addr;
    unsigned int id;
} Client;

static int server_fd = -1;

static Client *clients[MAX_CLIENTS];

static unsigned int next_client_id = 1;

#define BUFLEN 1550

static char buffer[BUFLEN];

static void close_client(Client *client)
{
    if (!client)
        return;

    printf(
        "Client %u disconnected\n",
        client->id
    );

    // close(client->fd);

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

static int add_client(struct sockaddr_in peer_addr)
{
    fprintf(stderr, "Peer dump:\n");
    dump_hex_simple(&peer_addr, sizeof(peer_addr));
    for (size_t i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] == NULL) {
            Client *client = malloc(sizeof(Client));

            if (!client)
                return -1;

            client->peer_addr = peer_addr;
            client->id = next_client_id++;

            clients[i] = client;

            printf(
                "New client %u connected\n",
                client->id
            );

            fprintf(stderr, "Added to idx %d\n", (int)i);

            return i;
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
        if (!clients[i]) continue;

        if (send_message(
            clients[i]->peer_addr,
            type,
            data,
            length
        ) < 0) {
            perror("broadcast send");

            remove_client(i);
        }
    }
}

static int find_client_by_peer(struct sockaddr_in peer_addr) {
    fprintf(stderr, "Seeking peer with address %s\n", inet_ntoa(peer_addr.sin_addr));
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] && !peer_compare(clients[i]->peer_addr, peer_addr)) {
            fprintf(stderr, "Found existing\n");
            return i;
        }
    }
    return -1;
}

static int accept_client(struct sockaddr_in peer_addr)
{
    int idx = find_client_by_peer(peer_addr);
    if (idx < 0) {
        fprintf(stderr, "Not found, adding\n");
        return add_client(peer_addr);
    }
    fprintf(stderr, "Found with idx %d\n", idx);

    return idx;
}

static int handle_client(size_t index, uint8_t type, char *data, uint32_t length)
{
    Client *client = clients[index];

    if (type == MSG_QUIT) {
        remove_client(index);
        return 0;
    }

    if (type != MSG_TEXT) { //&& type != MSG_FILE) {
        fprintf(stderr, "Unknown message type: %u\n", type);
        remove_client(index);
        return 0;
    }

    printf(
        "Received message from client %u (%u bytes)\n",
        client->id,
        length
    );

    fprintf(stderr, "Starting broadcast\n");

    broadcast_message(index, type, data, length);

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
            struct sockaddr_in peer_addr;
            uint8_t type;
            uint32_t length;
            int got = recv_message(&peer_addr, &type, buffer, &length);
            if (got == -2) continue;
            dump_hex_simple(&peer_addr, sizeof(peer_addr));
            fprintf(stderr, "Remembering client\n");
            int idx = accept_client(peer_addr);
            fprintf(stderr, "Handling message\n");
            handle_client(idx, type, buffer, length);
            fprintf(stderr, "Done\n");
            // if (accept_client() < 0)
            //     return -1;
        }
    }

    return 0;
}

int server_run(const char *address, uint16_t port)
{
    int result = EXIT_FAILURE;

    server_fd = create_socket(address, port);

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