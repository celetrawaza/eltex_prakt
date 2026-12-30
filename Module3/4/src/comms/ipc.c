#include "ipc.h"

#include <errno.h>
#include <stddef.h>

#ifdef USE_POSIX

#include <sys/mman.h>   // For shm_open, mmap
#include <fcntl.h>      // For O_* constants
#include <unistd.h>
// #include <pthread.h>
#include <stdio.h>

#define SEM_LIMIT 10

static sem_t sem[SEM_LIMIT];
static int sem_count = 0;

union sem_type sem_create(union ipc_id id, int flags) { //, int perms) {
    // sem_init(&sem[sem_count++], 0, 1);
    // union sem_type out;
    // out.sem = &sem[sem_count-1];
    // return out;
    union sem_type out;
    int flags_ = 0;
    flags_ |= (flags & IPC_CREAT) ? O_CREAT : 0;
    out.sem = sem_open(id.name, flags_, IPC_PERMS, 1);
    // perror("sem_create");
    return out;
}

int sem_close_my(union sem_type id) {
    return sem_close(id.sem);
}

int sem_delete(union ipc_id id) {
    sem_unlink(id.name);
}

int sem_operate(union sem_type id, short increment) {
    if (increment == SEM_LOCK) {
        sem_wait(id.sem);
    }
    if (increment == SEM_UNLOCK) {
        sem_post(id.sem);
    }
}

int shm_create(union ipc_id id, int flags) { //, int perms) {
    int flags_ = 0;
    flags_ |= (flags & IPC_CREAT) ? O_CREAT : 0;
    int out = shm_open(id.name, flags_ | O_RDWR, 0666);
    out += ftruncate(out, SHM_SIZE);
    return out;
}

void* shm_map(int id) {
    void* out = mmap(0, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, id, 0);
    if (out == MAP_FAILED) out = (void*)(-1);
    return out;
}

int shm_unmap(void* data) {
    return munmap(data, SHM_SIZE);
}

int shm_close(int id) {
    close(id);
}

int shm_delete(union ipc_id id) {
    shm_unlink(id.name);
}

#else

#include <sys/sem.h>
#include <sys/shm.h>
#include <stdio.h>

union sem_type sem_create(union ipc_id id, int flags) {//, int perms) {
    union sem_type out;
    out.sem_id = semget(id.key, 1, flags | IPC_PERMS);// | perms);
    return out;
}

int sem_close_my(union sem_type id) {
    return 0;
}

int sem_delete(union ipc_id id) {
    int sem = semget(id.key, 1, IPC_PERMS);
    return semctl(sem, 0, IPC_RMID);
}

static int simple_semop(int id, short inc) {
    if (inc == SEM_LOCK) {
        struct sembuf opdef[2] = {
            {0,0,0},
            {0,1,0}
        };
        return semop(id, opdef, 2);
    }
    if (inc == SEM_UNLOCK) {
        struct sembuf opdef[1] = {
            {0,-1,0}
        };
        return semop(id, opdef, 1);
    }
    fprintf(stderr, "Unknown semaphore operation %d\n", inc);
    errno = EINVAL;
    return -1;
    // struct sembuf opdef = {
    //     .sem_num = 0,
    //     .sem_op = inc,
    //     .sem_flg = SEM_UNDO
    // };
    // return semop(id, &opdef, 1);
}

int sem_operate(union sem_type id, short increment) {
    simple_semop(id.sem_id, increment);
}

int shm_create(union ipc_id id, int flags) { //, int perms) {
    return shmget(id.key, SHM_SIZE, flags | IPC_PERMS);// | perms);
}

void* shm_map(int id) {
    return (char *)shmat(id, NULL, 0);
}

int shm_unmap(void* data) {
    return shmdt(data);
}

int shm_close(int id) {
    return shmctl(id, IPC_RMID, NULL);
}

int shm_delete(union ipc_id id) {
    return 0;
}

#endif

