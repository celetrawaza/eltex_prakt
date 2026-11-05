#ifndef INC_3_1_FILE_H
#define INC_3_1_FILE_H
#include <signal.h>
#include <stdio.h>

#include "model/chmod.h"

Mode get_file_mode(char * filename);
FILE *safe_popen(const char *path, char *const argv[], pid_t *child_pid);
int popen_close(FILE *stream, pid_t child_pid);

#endif //INC_3_1_FILE_H
