#ifndef INC_3_7_PROTOCOL_H
#define INC_3_7_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#define MAX_MESSAGE_SIZE (64 * 1024)

#define MSG_TEXT 1
#define MSG_FILE 2
#define MSG_QUIT 3

#define HEADER_SIZE 5

typedef struct {
    uint8_t type;
    uint32_t length;
} MessageHeader;

int send_message(
    int fd,
    uint8_t type,
    const void *data,
    uint32_t length
);

int recv_message(
    int fd,
    uint8_t *type,
    void *buffer,
    uint32_t *length
);

#endif //INC_3_7_PROTOCOL_H
