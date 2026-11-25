#include "utility.h"
#include "io/file_transfer.h"
#include "io/ipc.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int transfer(const char* fifo_prefix, char* files[], int file_count) {
    IPC ipc = {0};

    ipc.p2c[0] = -1;
    ipc.p2c[1] = -1;
    ipc.c2p[0] = -1;
    ipc.c2p[1] = -1;

    DBG("Mode: %s\n",
        fifo_prefix ? "FIFO" : "pipe");

    // Initialize IPC

    int init_result;

    if (fifo_prefix)
        init_result = init_fifo(&ipc, fifo_prefix);
    else
        init_result = init_pipe(&ipc);

    if (init_result < 0) {
        perror("IPC initialization failed");
        close_ipc(&ipc);
        return EXIT_FAILURE;
    }

    // Create child process

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        close_ipc(&ipc);
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        // Child

        // if (!ipc.is_fifo) {
        //     close_fd(&ipc.p2c[1]);
        //     close_fd(&ipc.c2p[0]);
        // }

        int result = child_process(&ipc);

        /*
         * Do not use exit() after fork: _exit() avoids
         * flushing inherited stdio buffers.
         */

        _exit(result == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    // Parent

    int result = parent_process(&ipc, files, file_count);

    /*
     * Close all parent descriptors before wait().
     * This also lets child observe EOF if communication failed.
     */

    // close_fd(&ipc.p2c[1]);
    // close_fd(&ipc.c2p[0]);

    /*
     * Parent must not close child-owned pipe descriptors,
     * but they were already closed in the child process.
     */

    // if (ipc.is_fifo) {
    //     /*
    //      * The parent owns the FIFO paths and removes them
    //      * after the communication descriptors are closed.
    //      */
    //     close_ipc(&ipc);
    // } else {
    //     close_fd(&ipc.p2c.read_fd);
    //     close_fd(&ipc.c2p.write_fd);
    // }

    close_ipc(&ipc);

    // Wait for child termination.

    int status;
    pid_t waited;

    do {
        waited = waitpid(pid, &status, 0);
    } while (waited < 0 && errno == EINTR); // todo check wait

    if (waited < 0) {
        perror("waitpid failed");
        return EXIT_FAILURE;
    }

    DBG("Child process terminated\n");

    if (result < 0) {
        ERROR("Bad parent result");
        return EXIT_FAILURE;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr,
                "[ERROR] Child process terminated abnormally\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    const char *fifo_prefix = NULL;

    int opt;

    while ((opt = getopt(argc, argv, "p:")) != -1) {
        switch (opt) {
        case 'p':
            fifo_prefix = optarg;
            break;

        default:
            fprintf(stderr,
                    "Usage: %s [-p fifo_prefix] file1 [file2 ...]\n",
                    argv[0]);
            return EXIT_FAILURE;
        }
    }

    int file_count = argc - optind;

    if (file_count <= 0) {
        fprintf(stderr,
                "Usage: %s [-p fifo_prefix] file1 [file2 ...]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    // /*
    //  * Ignore SIGPIPE so broken communication is handled
    //  * through write() returning EPIPE.
    //  */
    //
    // signal(SIGPIPE, SIG_IGN);

    int result = transfer(fifo_prefix, argv + optind, file_count);
    if (result != 0) {
        return result;
    }

    DBG("Program completed successfully\n");

    return EXIT_SUCCESS;
}
