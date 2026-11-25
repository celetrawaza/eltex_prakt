#ifndef INC_3_1_IO_GENERAL_H
#define INC_3_1_IO_GENERAL_H

#include <stddef.h>

// ------------------------------------------------------------
// Utility functions
// ------------------------------------------------------------

void close_fd(int *fd);

int write_all(int fd, const void *buffer, size_t size);

/*
 * Returns:
 *  1 - complete message read
 *  0 - EOF before reading anything
 * -1 - error or incomplete message
 */
int read_all(int fd, void *buffer, size_t size);

#endif //INC_3_1_IO_GENERAL_H
