#include "io_general.h"

#include <unistd.h>


// ------------------------------------------------------------
// Utility functions
// ------------------------------------------------------------

void close_fd(int *fd)
{
    if (*fd >= 0) {
        close(*fd);
        *fd = -1;
    }
}

int write_all(int fd, const void *buffer, size_t size)
{
    const char *ptr = buffer;

    while (size > 0) {
        ssize_t n = write(fd, ptr, size);

        if (n < 0) {
            // if (errno == EINTR)
            //     continue;

            return -1;
        }

        if (n == 0) {
            // errno = EIO;
            return -1;
        }

        ptr += n;
        size -= n;
    }

    return 0;
}

int read_all(int fd, void *buffer, size_t size)
{
    char *ptr = buffer;
    size_t total = 0;

    while (total < size) {
        ssize_t n = read(fd, ptr + total, size - total);

        if (n < 0) {
            // if (errno == EINTR)
            //     continue;

            return -1;
        }

        if (n == 0) {
            if (total == 0)
                return 0;

            // errno = EPIPE;
            return -1;
        }

        total += n;
    }

    return 1;
}
