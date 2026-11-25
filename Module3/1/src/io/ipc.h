#ifndef INC_3_1_IPC_H
#define INC_3_1_IPC_H

#include <stddef.h>
#include <linux/limits.h>

#define BUFFER_SIZE 100

typedef enum {
    READY,
    FILEINFO,
    FILEDATA,
    FILEOVER,
    ACK,
    OVER
} MessageType;

typedef struct {
    MessageType type;
    char data[BUFFER_SIZE];
    size_t data_length;
} Message;

typedef struct {
    int p2c[2]; // parent to child
    int c2p[2]; // child to parent
    int is_fifo;
    char fifo_p2c[PATH_MAX];
    char fifo_c2p[PATH_MAX];
} IPC;


// ------------------------------------------------------------
// Message protocol
// ------------------------------------------------------------
int send_message(int fd, Message *msg);
int receive_message(int fd, Message *msg);
int send_simple(int fd, MessageType type);
int expect_message(int fd, MessageType expected);

// ------------------------------------------------------------
// IPC initialization & cleanup
// ------------------------------------------------------------
int init_pipe(IPC *ipc);
int init_fifo(IPC *ipc, const char *prefix);
void cleanup_fifo(IPC *ipc);
void close_ipc(IPC *ipc);

#endif //INC_3_1_IPC_H
