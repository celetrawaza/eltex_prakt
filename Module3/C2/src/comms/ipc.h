#ifndef INC_3_C2_IPC_H
#define INC_3_C2_IPC_H

#include <stdint.h>
#include <sys/types.h>

#define MAX_CLIENTS 128

typedef enum {
    MSG_TASK = 1,
    MSG_GET_STATUS,
    MSG_STATUS,
    MSG_QUIT,
    MSG_TERMINATED // todo review
} MessageType;

typedef enum {
    AVAILABLE = 0,
    BUSY = 1
} Status;

typedef struct {
    uint8_t type;
    pid_t pid;
    uint64_t seconds;
    uint8_t status;
} Message;

static inline Message make_message(
    MessageType type,
    pid_t pid,
    uint64_t seconds,
    Status status
) {
    Message msg = {
        .type = (uint8_t)type,
        .pid = pid,
        .seconds = seconds,
        .status = (uint8_t)status
    };

    return msg;
}

#endif //INC_3_C2_IPC_H
