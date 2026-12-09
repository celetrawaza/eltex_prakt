#ifndef INC_3_7_NET_H
#define INC_3_7_NET_H

#include <netinet/in.h>

static int parse_address(
    const char *address,
    char *ip,
    size_t ip_size,
    uint16_t *port
);

int create_client_socket(const char *address);
int create_server_socket(const char *address);

#endif //INC_3_7_NET_H
