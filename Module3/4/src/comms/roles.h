#ifndef INC_3_4_ROLES_H
#define INC_3_4_ROLES_H

#include "comms/ipc.h"
// #include <sys/ipc.h>

int signal_init();
int producer(union ipc_id key);
int consumer(union ipc_id key);

#endif //INC_3_4_ROLES_H
