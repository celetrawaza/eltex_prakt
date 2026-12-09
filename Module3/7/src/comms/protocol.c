#include "protocol.h"

#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <string.h>

static int send_all(int fd, const void *buffer, size_t length)
{
    const char *ptr = buffer;
    size_t sent = 0;

    while (sent < length) {
        ssize_t result = send(fd, ptr + sent, length - sent, 0);

        if (result < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (result == 0)
            return -1;

        sent += result;
    }

    return 0;
}

static int recv_all(int fd, void *buffer, size_t length)
{
    char *ptr = buffer;
    size_t received = 0;

    while (received < length) {
        ssize_t result = recv(
            fd,
            ptr + received,
            length - received,
            0
        );

        if (result < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (result == 0)
            return -1;

        received += result;
    }

    return 0;
}

int send_message(
    int fd,
    uint8_t type,
    const void *data,
    uint32_t length
)
{
    if (length > MAX_MESSAGE_SIZE) {
        errno = EMSGSIZE;
        return -1;
    }

    uint32_t network_length = htonl(length);

    if (send_all(fd, &type, sizeof(type)) < 0)
        return -1;

    if (send_all(fd, &network_length, sizeof(network_length)) < 0)
        return -1;

    if (length > 0) {
        if (send_all(fd, data, length) < 0)
            return -1;
    }

    return 0;
}

int recv_message(
    int fd,
    uint8_t *type,
    void *buffer,
    uint32_t *length
)
{
    uint32_t network_length;

    if (recv_all(fd, type, sizeof(*type)) < 0)
        return -1;

    if (recv_all(fd, &network_length, sizeof(network_length)) < 0)
        return -1;

    *length = ntohl(network_length);

    if (*length > MAX_MESSAGE_SIZE) {
        errno = EMSGSIZE;
        return -1;
    }

    if (*length > 0) {
        if (recv_all(fd, buffer, *length) < 0)
            return -1;
    }

    return 0;
}