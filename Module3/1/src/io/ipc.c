#include "ipc.h"
#include "io_general.h"
#include "utility.h"

#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>

int send_message(int fd, Message *msg)
{
    return write_all(fd, msg, sizeof(*msg));
}

int receive_message(int fd, Message *msg)
{
    int result = read_all(fd, msg, sizeof(*msg));

    if (result != 1) {
        ERROR("Error calling read_all\n");
        // if (result == 0)
        //     errno = EPIPE;

        return -1;
    }

    if (msg->data_length > BUFFER_SIZE) {
        ERROR("Received more than buffer size\n");
        // errno = EPROTO;
        return -1;
    }

    return 0;
}

int send_simple(int fd, MessageType type)
{
    Message msg = {0};

    msg.type = type;

    DBG("Sending message type=%d\n", type);

    return send_message(fd, &msg);
}

int expect_message(int fd, MessageType expected)
{
    Message msg;

    if (receive_message(fd, &msg) < 0)
        return -1;

    DBG("Received message type=%d, expected=%d\n",
        msg.type, expected);

    if (msg.type != expected) {
        // errno = EPROTO;
        ERROR("Mismatching message types\n");
        return -1;
    }

    return 0;
}

int init_pipe(IPC *ipc)
{
    int p2c[2];
    int c2p[2];

    if (pipe(p2c) < 0)
        return -1;

    if (pipe(c2p) < 0) {
        int saved_errno = errno;

        close_fd(&p2c[0]);
        close_fd(&p2c[1]);

        errno = saved_errno;
        return -1;
    }

    ipc->p2c[0] = p2c[0];
    ipc->p2c[1] = p2c[1];

    ipc->c2p[0] = c2p[0];
    ipc->c2p[1] = c2p[1];

    ipc->is_fifo = 0;

    DBG("Created anonymous pipes\n");

    return 0;
}

int init_fifo(IPC *ipc, const char *prefix)
{
    snprintf(ipc->fifo_p2c, PATH_MAX, "%s.%s", prefix, "to_child");
    snprintf(ipc->fifo_c2p, PATH_MAX, "%s.%s", prefix, "to_parent");

    if (mkfifo(ipc->fifo_p2c, 0600) < 0)
        return -1;
    DBG("Created FIFO: %s\n", ipc->fifo_p2c);

    if (mkfifo(ipc->fifo_c2p, 0600) < 0) {
        int saved_errno = errno;

        unlink(ipc->fifo_p2c);

        errno = saved_errno;
        return -1;
    }
    DBG("Created FIFO: %s\n", ipc->fifo_c2p);

    ipc->is_fifo = 1;

    return 0;
}

void cleanup_fifo(IPC *ipc)
{
    if (!ipc->is_fifo) return;
    unlink(ipc->fifo_p2c);
    unlink(ipc->fifo_c2p);
}

void close_ipc(IPC *ipc)
{
    close_fd(&ipc->p2c[0]);
    close_fd(&ipc->p2c[1]);

    close_fd(&ipc->c2p[0]);
    close_fd(&ipc->c2p[1]);

    if (ipc->is_fifo)
        cleanup_fifo(ipc);
}
