#include "net.h"

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>

#define BACKLOG 16

static int parse_address(
    const char *address,
    char *ip,
    size_t ip_size,
    uint16_t *port
)
{
    const char *separator = strrchr(address, ':');

    if (!separator || separator == address) {
        fprintf(stderr, "Invalid address: %s\n", address);
        return -1;
    }

    size_t ip_length = separator - address;

    if (ip_length >= ip_size)
        return -1;

    memcpy(ip, address, ip_length);
    ip[ip_length] = '\0';

    char *end;
    errno = 0;

    unsigned long value = strtoul(separator + 1, &end, 10);

    if (errno || *end != '\0' || value == 0 || value > 65535) {
        fprintf(stderr, "Invalid port: %s\n", separator + 1);
        return -1;
    }

    *port = (uint16_t)value;

    return 0;
}

int create_client_socket(const char *address)
{
    char ip[INET_ADDRSTRLEN];
    uint16_t port;

    if (parse_address(address, ip, sizeof(ip), &port) < 0)
        return -1;

    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(port)
    };

    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid IPv4 address: %s\n", ip);
        close(fd);
        return -1;
    }

    if (connect(
        fd,
        (struct sockaddr *)&server_addr,
        sizeof(server_addr)
    ) < 0) {
        perror("connect");
        close(fd);
        return -1;
    }

    return fd;
}

int create_server_socket(const char *address)
{
    char ip[INET_ADDRSTRLEN];
    uint16_t port;

    if (parse_address(address, ip, sizeof(ip), &port) < 0)
        return -1;

    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0) {
        perror("socket");
        return -1;
    }

    int reuse = 1;

    if (setsockopt(
        fd,
        SOL_SOCKET,
        SO_REUSEADDR,
        &reuse,
        sizeof(reuse)
    ) < 0) {
        perror("setsockopt");
        close(fd);
        return -1;
    }

    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(port)
    };

    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid IPv4 address: %s\n", ip);
        close(fd);
        return -1;
    }

    if (bind(
        fd,
        (struct sockaddr *)&server_addr,
        sizeof(server_addr)
    ) < 0) {
        perror("bind");
        close(fd);
        return -1;
    }

    if (listen(fd, BACKLOG) < 0) {
        perror("listen");
        close(fd);
        return -1;
    }

    return fd;
}
