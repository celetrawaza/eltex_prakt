#ifndef INC_3_1_FILE_TRANSFER_H
#define INC_3_1_FILE_TRANSFER_H

#include "ipc.h"

// ------------------------------------------------------------
// Child process
// ------------------------------------------------------------
int child_process(IPC *ipc);

// ------------------------------------------------------------
// Parent process
// ------------------------------------------------------------
int transfer_file(IPC *ipc, const char *filename);
int parent_process(IPC *ipc, char **files, int file_count);

#endif //INC_3_1_FILE_TRANSFER_H
