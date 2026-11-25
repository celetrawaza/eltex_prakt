#include "file_transfer.h"
#include "io_general.h"
#include "utility.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

// ------------------------------------------------------------
// Child process
// ------------------------------------------------------------

int child_process(IPC *ipc)
{
    int input_fd = -1;
    int output_fd = -1;

    if (ipc->is_fifo) {
        /*
         * Parent opens the first FIFO for writing.
         * These blocking opens synchronize both processes.
         */

        input_fd = open(ipc->fifo_p2c, O_RDONLY);

        if (input_fd < 0) {
            // perror("child: open FIFO input");
            // return 1;
            ERROR("Error opening child read\n");
            goto fatal_error;
        }

        output_fd = open(ipc->fifo_c2p, O_WRONLY);

        if (output_fd < 0) {
            // perror("child: open FIFO output");
            // close_fd(&input_fd);
            // return 1;
            ERROR("Error opening parent write\n");
            goto fatal_error;
        }
    } else {
        input_fd = ipc->p2c[0];
        output_fd = ipc->c2p[1];

        close_fd(&ipc->p2c[1]);
        close_fd(&ipc->c2p[0]);
    }

    DBG("Child started\n");

    // Signal readiness.

    if (send_simple(output_fd, READY) < 0)
        goto fatal_error;

    Message msg = {0};
    int file_fd = -1;

    while (1) {
        if (receive_message(input_fd, &msg) < 0)
            goto fatal_error;

        switch (msg.type) {

        case FILEINFO: {
            size_t file_size;
            char filename[PATH_MAX];

            if (msg.data_length <= sizeof(file_size)) // check if contains size info
                goto protocol_error;

            memcpy(&file_size, msg.data, sizeof(file_size)); // get size info

            size_t name_length =
                msg.data_length - sizeof(file_size);

            if (name_length == 0 || // check if contains name info
                name_length >= sizeof(filename))
                goto protocol_error;

            memcpy(filename,
                   msg.data + sizeof(file_size),
                   name_length);

            filename[name_length] = '\0';

            /*
             * Reject embedded null bytes in the filename.
             */
            if (strlen(filename) != name_length) // recheck name length
                goto protocol_error;

            // char *target = malloc(name_length + 6);

            // if (!target)
            //     goto error;

            static const char * suffix = ".copy";

            snprintf(filename+strlen(filename), PATH_MAX-strlen(filename), "%s", suffix);

            // memcpy(target, filename, name_length);
            // memcpy(target + name_length, ".copy", 6);

            DBG("Child: receiving file %s (%zu bytes)\n",
                filename, file_size);

            // close_fd(&output_fd == NULL ? &output_fd : &output_fd);
            // /* output_fd here is the communication descriptor.
            //    The destination file has its own descriptor below. */

            file_fd = open(filename,
                               O_WRONLY | O_CREAT | O_TRUNC,
                               0666);

            // free(target);

            if (file_fd < 0) {
                perror("child: failed to open destination");
                goto fatal_error;
            }

            /*
             * ACK means destination file is ready.
             */

            if (send_simple(output_fd, ACK) < 0) {
                ERROR("Error sending first ACK\n");
                close_fd(&file_fd);
                goto fatal_error;
            }

            // == Singular file transfer loop ==

            size_t received = 0;

            while (received < file_size) {
                // Message data;

                if (receive_message(input_fd, &msg) < 0) {
                    close_fd(&file_fd);
                    goto fatal_error;
                }

                if (msg.type != FILEDATA ||
                    msg.data_length == 0 ||
                    msg.data_length > BUFFER_SIZE ||
                    msg.data_length > file_size - received) {
                    ERROR("Message type or size mismatch\n");
                    close_fd(&file_fd);
                    goto protocol_error;
                }

                if (write_all(file_fd,
                              msg.data,
                              msg.data_length) < 0) {
                    perror("child: failed to write to destination");
                    close_fd(&file_fd);
                    goto fatal_error;
                }

                received += msg.data_length;

                DBG("Child: received %zu/%zu bytes\n", received, file_size);

                if (send_simple(output_fd, ACK) < 0) {
                    ERROR("Failed to send next ACK\n");
                    close_fd(&file_fd);
                    goto fatal_error;
                }
            }

            close_fd(&file_fd);
            break;
        }

        case FILEOVER:
            /*
             * The current file has been completely transferred.
             * Parent has finished sending its contents.
             */

            close_fd(&file_fd);

            if (send_simple(output_fd, ACK) < 0)
                goto fatal_error;

            DBG("Child: file transfer completed\n");
            break;

        case OVER:
            DBG("Child: received OVER, terminating\n");

            close_fd(&input_fd);
            close_fd(&output_fd);

            return 0;

        default:
            goto protocol_error;
        }
        continue;
        // other handlers go here
    }

protocol_error:
    ERROR("Unknown message type\n");
    // errno = EPROTO;

fatal_error:
    perror("child process");

    close_fd(&input_fd);
    close_fd(&output_fd);
    close_fd(&file_fd);

    return 1;
}

// ------------------------------------------------------------
// Parent process
// ------------------------------------------------------------

int transfer_file(IPC *ipc, const char *filename)
{
    int fd = open(filename, O_RDONLY);

    if (fd < 0) {
        ERROR("Cannot open '%s': %s\n",
                filename, strerror(errno));
        return 0;
    }

    struct stat st;

    if (fstat(fd, &st) < 0) {
        perror("fstat error");
        close_fd(&fd);
        return -1;
    }

    if (!S_ISREG(st.st_mode) || st.st_size < 0) {
        ERROR("'%s' is not a regular file\n",
                filename);
        close_fd(&fd);
        return 0;
    }

    size_t file_size = st.st_size;

    size_t name_length = strlen(filename);

    size_t data_size = name_length + sizeof(file_size);

    if (data_size > BUFFER_SIZE) {
        fprintf(stderr, "Filename is too long: '%s'\n",
                filename);
        close_fd(&fd);
        return 0;
    }

    DBG("Parent: sending file %s (%zu bytes)\n",
        filename, file_size);

    // Send FILEINFO.

    Message msg = {0};

    msg.type = FILEINFO;
    msg.data_length = data_size;

    memcpy(msg.data, &file_size, sizeof(file_size));
    memcpy(msg.data + sizeof(file_size),
           filename,
           name_length);
    msg.data[data_size] = '\0';

    if (send_message(ipc->p2c[1], &msg) < 0) {
        ERROR("Error sending FILEINFO\n");
        goto error;
    }

    if (expect_message(ipc->c2p[0], ACK) < 0) {
        ERROR("Received not ACK\n");
        goto error;
    }

    // Send FILEDATA blocks.

    size_t sent = 0;

    while (sent < file_size) {
        // Message data = {0};
        // msg;

        size_t chunk_size = BUFFER_SIZE;

        size_t remaining = file_size - sent;

        if (remaining < chunk_size)
            chunk_size = remaining;

        ssize_t n;

        do {
            n = read(fd, msg.data, chunk_size);
        } while (n < 0 && errno == EINTR);

        if (n < 0) {
            perror("parent: failed to read source");
            goto error;
        }

        if (n == 0) {
            ERROR(
                    "File changed or truncated during transfer: %s\n",
                    filename);
            // errno = EIO;
            goto error;
        }

        msg.type = FILEDATA;
        msg.data_length = n;

        if (send_message(ipc->p2c[1],
                         &msg) < 0) {
            ERROR("Failed to send FILEDATA\n");
            goto error;
        }

        if (expect_message(ipc->c2p[0], ACK) < 0) {
            ERROR("Received not ACK after sending FILEDATA\n");
            goto error;
        }

        sent += n;

        DBG("Parent: sent %zu/%zu bytes\n",
            sent, file_size);
    }

    // Notify child that current file is finished.

    if (send_simple(ipc->p2c[1], FILEOVER) < 0) {
        ERROR("Failed to send FILEOVER\n");
        goto error;
    }

    if (expect_message(ipc->c2p[0], ACK) < 0) {
        ERROR("Failed to get ACK after FILEOVER\n");
        goto error;
    }

    close_fd(&fd);

    DBG("Parent: file transfer completed: %s\n", filename);

    return 0;

error:
    close_fd(&fd);
    return -1;
}

int parent_process(IPC *ipc, char **files, int file_count)
{
    int input_fd;
    int output_fd;

    if (ipc->is_fifo) {
        /*
         * Child opens FIFO input first.
         * Parent opens the matching output endpoint.
         */

        output_fd = open(ipc->fifo_p2c, O_WRONLY);

        if (output_fd < 0) {
            perror("parent: open FIFO output");
            return -1;
        }

        input_fd = open(ipc->fifo_c2p, O_RDONLY);

        if (input_fd < 0) {
            perror("parent: open FIFO input");
            close_fd(&output_fd);
            return -1;
        }

        ipc->p2c[1] = output_fd;
        ipc->c2p[0] = input_fd;
    } else {
        output_fd = ipc->p2c[1];
        input_fd = ipc->c2p[0];

        close_fd(&ipc->p2c[0]);
        close_fd(&ipc->c2p[1]);
    }

    DBG("Parent started\n");

    // Wait until child is ready.

    if (expect_message(input_fd, READY) < 0) {
        perror("parent: failed waiting for READY");
        return -1;
    }

    // Transfer all files.

    for (int i = 0; i < file_count; i++) {
        if (transfer_file(ipc, files[i]) < 0) {
            perror("parent: transfer failed");
            return -1;
        }
    }

    // Finish communication.

    if (send_simple(output_fd, OVER) < 0) {
        perror("parent: failed sending OVER");
        return -1;
    }

    DBG("Parent: OVER sent\n");

over:
    close_fd(&output_fd);
    close_fd(&input_fd);

    return 0;
}

