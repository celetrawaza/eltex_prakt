#include "roles.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ipc.h"
#include "utility.h"

static volatile sig_atomic_t keep_running = 1;

void signal_handle(int sig) {
    keep_running = 0;
}

int signal_init() {
    keep_running = 1;

    struct sigaction sa;
    sa.sa_handler = signal_handle;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGINT);
    sigaddset(&sa.sa_mask, SIGTERM);
    sa.sa_flags = 0; // Critical: no SA_RESTART

    if (sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("sigaction");
        return -1;
    }
    return 0;
}

typedef int num_t;

#define BLOCK_MAX_NUMS 10
#define NUM_MAX 100

struct block_prefix {
    int count;
    int next_block;
};

static int random_int(int limit) {
    return rand() % limit;
}

static inline int calc_block_size(struct block_prefix prefix) {
    return sizeof(struct block_prefix) + (prefix.count * sizeof(num_t));
}

static inline int get_last_block_index(char *data, int start_index, int stop_at_unprocessed) {
    int last_block_index;
    for (
        last_block_index = start_index;
        ((struct block_prefix*)(data+last_block_index))->next_block > 0 && (!stop_at_unprocessed || ((struct block_prefix*)(data+last_block_index))->count == 0);
        last_block_index = ((struct block_prefix*)(data+last_block_index))->next_block
    ) {
        // struct block_prefix* p = (struct block_prefix*)(data+last_block_index);
        // fprintf(stderr, "Considering block %d\tcount %d\tnext%d\n", last_block_index, p->count, p->next_block);
    }
    return last_block_index;
}

static void minmax(int* nums, int size, int*min, int *max) {
    if (size <= 0) return;
    *min = *nums;
    *max = *nums;
    for (int i = 0; i < size; i++) {
        *min = MIN(nums[i], *min);
        *max = MAX(nums[i], *max);
    }
}

static void block_debug(int index, struct block_prefix prefix) {
    fprintf(stderr, "\tBlock %d\tcount %d\tnext %d\n", index, prefix.count, prefix.next_block);
}

int producer(union ipc_id key) {
    // init
    // int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    int shmid = shm_create(key, IPC_CREAT);
    if (shmid == -1) { perror("shmget"); return 1; }
    // char *data = (char *)shmat(shmid, NULL, 0);
    char *data = shm_map(shmid);
    if (data == (char *)(-1)) {
        perror("shmat");
        return 1;
    }
    struct block_prefix prefix = {.count = 0, .next_block = 0};
    memcpy(data, &prefix, sizeof(prefix));

    union sem_type semid = sem_create(key, IPC_CREAT);
    // if (semid == -1) { perror("semget"); return 1; } // todo fix
    // if (sem_operate(semid, SEM_UNLOCK) == -1) {
    //     if (errno == EINTR) {
    //         fprintf(stderr, "Interrupted");
    //         goto cleanup;
    //     }
    //     perror("semop unlock");
    //     goto cleanup;
    // }
    // union semun arg;
    // arg.val = 1;
    // if (semctl(semid, 0, SETVAL, arg) == -1) {
    //     perror("semctl SETVAL");
    //     return 1;
    // }

    // lifecycle

    // I. fill
    fprintf(stderr, "Filling numbers...\n");
    int full = 0;
    int last_block_index = 0;
    do {
        if (sem_operate(semid, SEM_LOCK) == -1) {
            if (errno == EINTR) {
                fprintf(stderr, "Interrupted\n");
                goto cleanup;
            }
            perror("semop lock");
            goto cleanup;
        }
        // get to last block
        last_block_index = get_last_block_index(data, last_block_index, 0);

        // fill block
        struct block_prefix next_prefix = {.count = random_int(BLOCK_MAX_NUMS), .next_block = 0};
        struct block_prefix* last_block_prefix = ((struct block_prefix*)(data+last_block_index));
        int next_block_index = last_block_index + calc_block_size(*last_block_prefix);
        if (next_block_index + calc_block_size(next_prefix) > SHM_SIZE) {
            // last prefix is last overall
            last_block_prefix->next_block = 0;
            full = 1;
            goto _continue;
        }
        last_block_prefix->next_block = next_block_index;
        *(struct block_prefix*)(data+next_block_index) = next_prefix;
        int *nums = (int*)(data+next_block_index+sizeof(struct block_prefix));
        for (int i = 0; i < next_prefix.count; i++) {
            nums[i] = random_int(NUM_MAX);
            fprintf(stderr, "%d\t", nums[i]);
        }
        fprintf(stderr, "\n");

    _continue:
        if (sem_operate(semid, SEM_UNLOCK) == -1) {
            if (errno == EINTR) {
                fprintf(stderr, "Interrupted\n");
                goto cleanup;
            }
            perror("semop unlock");
            goto cleanup;
        }
    } while (!full && keep_running);
    if (!keep_running) goto cleanup;

    // II. check
    fprintf(stderr, "Waiting until processed...\n");
    int processed = 0;
    last_block_index = 0;
    do {
        if (sem_operate(semid, SEM_LOCK) == -1) {
            if (errno == EINTR) {
                fprintf(stderr, "Interrupted\n");
                goto cleanup;
            }
            perror("semop lock");
            goto cleanup;
        }
        last_block_index = get_last_block_index(data, last_block_index, 1);
        struct block_prefix *last_block = (struct  block_prefix*)(data+last_block_index);
        block_debug(last_block_index, *last_block);
        // if not last then wait more
        if (last_block->count == 0 && last_block->next_block == 0 && last_block_index) {
            processed = 1;
        }

        // sleep(5); // debug

        if (sem_operate(semid, SEM_UNLOCK) == -1) {
            if (errno == EINTR) {
                fprintf(stderr, "Interrupted\n");
                goto cleanup;
            }
            perror("semop lock");
            goto cleanup;
        }
        if (sleep(1)) {
            perror("sleep");
        }
    } while (!processed && keep_running);
    if (!keep_running) goto cleanup;

    // cleanup
cleanup:
    fprintf(stderr, "Cleanup\n");
    // if (semctl(semid, 0, IPC_RMID) == -1) {
    if (sem_close_my(semid) == -1) {
        perror("semctl close");
        // return 1;
    }
    if (sem_delete(key) == -1) {
        perror("semctl unlink");
        // return 1;
    }
    // if (shmdt(data) == -1) {
    if (shm_unmap(data) == -1) {
        perror("shmdt");
        // return 1;
    }
    if (shm_close(shmid) == -1) {
        perror("shm close");
        // return 1;
    }
    // if (shmctl(shmid, IPC_RMID, NULL) == -1) {
    if (shm_delete(key) == -1) {
        perror("shm delete");
        // return 1;
    }

    return 0;
}

int consumer(union ipc_id key) {
    // init
    // int semid = semget(key, 1, 0666);
    union sem_type semid = sem_create(key, 0);
    // if (semid == -1) { perror("semget"); return 1; }// todo fix

    // int shmid = shmget(key, SHM_SIZE, 0666);
    int shmid = shm_create(key, 0);
    if (shmid == -1) { perror("shmget"); return 1; }
    // char *data = (char *)shmat(shmid, NULL, 0);
    char *data = shm_map(shmid);
    if (data == (char *)(-1)) {
        perror("shmat");
        return 1;
    }

    // lifecycle

    // I. fill
    fprintf(stderr, "Consuming numbers...\n");
    int finished = 0;
    int last_block_index = 0;
    do {
        if (sem_operate(semid, SEM_LOCK) == -1) {
            if (errno == EINTR) {
                fprintf(stderr, "Interrupted\n");
                goto cleanup;
            }
            perror("semop lock");
            goto cleanup;
        }
        // get to last block
        last_block_index = get_last_block_index(data, last_block_index, 1);

        // consume
        struct block_prefix* last_block = (struct  block_prefix*)(data+last_block_index);
        block_debug(last_block_index, *last_block);
        if (last_block->next_block == 0 && last_block->count == 0) {
            finished = 1;
            goto _continue;
        }
        if (last_block->count <= 0) {
            goto _continue;
        }
        int *nums = (int*)(data+last_block_index+sizeof(struct block_prefix));
        int min, max;
        minmax(nums, last_block->count, &min, &max);
        fprintf(stderr, "Block\t%d\tmin%d\tmax%d\n", last_block_index, min, max);
        last_block->count = 0;

        // sleep(5); // debug

    _continue:
        if (sem_operate(semid, SEM_UNLOCK) == -1) {
            if (errno == EINTR) {
                fprintf(stderr, "Interrupted\n");
                goto cleanup;
            }
            perror("semop lock");
            goto cleanup;
        }
        if (sleep(1)) {
            perror("sleep");
        }
    } while (!finished && keep_running);
    if (!keep_running) goto cleanup;

    // cleanup
cleanup:
    fprintf(stderr, "Over\n");
    // if (shmdt(data) == -1) {
    if (shm_unmap(data) == -1) {
        perror("shmdt");
        // return 1;
    }

    return 0;
}
