#include "file.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

FILE *safe_popen(const char *path, char *const argv[], pid_t *child_pid) {
    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("pipe");
        return NULL;
    }

    *child_pid = fork();
    if (*child_pid == -1) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return NULL;
    }

    if (*child_pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[1]);

        execv(path, argv);

        perror("execv failed");
        exit(EXIT_FAILURE);
    }

    close(pipefd[1]);

    return fdopen(pipefd[0], "r");
}

int popen_close(FILE *stream, pid_t child_pid) {
    fclose(stream);
    int status;
    waitpid(child_pid, &status, 0);
    return status;
}

Mode get_file_mode(char *filename) {
    Mode out = MODE_NULL;
    char *args[] = {
        "/usr/bin/stat",
        "--format=%a",
        filename,
        NULL
    };
    pid_t child_pid = 0;
    FILE *stream = safe_popen(args[0], args, &child_pid);
    if (stream == NULL) {
        return out;
    }

    // skip leading
    char buffer[256];
    if (fgets(buffer, sizeof(buffer), stream) == NULL) {
        goto cleanup;
    }
    char *start = strtok(buffer, " \n\r\t");
    if (start == NULL) goto cleanup;
    size_t chars = strlen(start);
    start += (chars-ROLES_COUNT);
    for (int pos = 0; pos < ROLES_COUNT; pos++) {
        perms_by_index(out, pos) = octal_to_perms(start[pos]);
    }

cleanup:
    popen_close(stream, child_pid);
    return out;
}
