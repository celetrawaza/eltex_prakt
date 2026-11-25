#ifndef INC_3_4_IPC_H
#define INC_3_4_IPC_H

#include <semaphore.h>
#include <sys/ipc.h>

#define SHM_SIZE (50*sizeof(num_t))
#define IPC_PERMS 0666

typedef int num_t;

union ipc_id {
    key_t key;
    const char* name;
};

union sem_type {
    int sem_id;
    sem_t *sem;
};

#define SEM_LOCK (-1)
#define SEM_UNLOCK (1)

union sem_type sem_create(union ipc_id id, int flags);//, int perms);
int sem_close_my(union sem_type id);
int sem_delete(union ipc_id id);
int sem_operate(union sem_type id, short increment);

int shm_create(union ipc_id id, int flags);//, int perms);
void* shm_map(int id);
int shm_unmap(void* data);
int shm_close(int id);
int shm_delete(union ipc_id id);

#endif //INC_3_4_IPC_H
