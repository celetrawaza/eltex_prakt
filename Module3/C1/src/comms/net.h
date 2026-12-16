#ifndef INC_3_7_NET_H
#define INC_3_7_NET_H

#include <netinet/in.h>

// static int parse_address(
//     const char *address,
//     char *ip,
//     size_t ip_size,
//     uint16_t *port
// );

// int create_client_socket(const char *address);
// int create_server_socket(const char *address);

int parse_peer(struct sockaddr_in* peer, const char *ip, uint16_t port);
int create_socket(const char *address, uint16_t port);

#define MAX_MESSAGE_SIZE (64 * 1024)

#define MSG_TEXT 1
// #define MSG_FILE 2
#define MSG_QUIT 3

#define HEADER_SIZE 5

extern struct sockaddr_in my_addr;
// extern struct sockaddr_in peer_addr;

typedef struct {
    uint8_t type;
    uint32_t length;
} MessageHeader;

int send_message(
    struct sockaddr_in dest_addr,
    uint8_t type,
    const void *data,
    uint32_t length
);

int recv_message(
    struct sockaddr_in *src_addr,
    uint8_t *type,
    void *data,
    uint32_t *length
);

int peer_compare(struct sockaddr_in peer1, struct sockaddr_in peer2);

#endif //INC_3_7_NET_H
