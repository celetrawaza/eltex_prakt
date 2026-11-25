#include <errno.h>
#include <mqueue.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "utility.h"

#define MESSAGE_LENGTH 10

#define QUEUE_NAME "/mq_demo"
#define QUEUE_MESSAGE_SIZE 100
#define QUEUE_MESSAGE_PRIORITY 1

static volatile sig_atomic_t keep_running = 1;
static volatile sig_atomic_t keep_reading = 1;

void signal_handle(int sig) {
    if (sig == SIGINT) {
        keep_reading = 0;
    }
    if (sig == SIGTERM) {
        keep_reading = 0;
        keep_running = 0;
    }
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

static int open_queues(mqd_t *mq1, mqd_t *mq2) {
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = QUEUE_MESSAGE_SIZE;
    int retry_status = 0;
queue_open:
    fprintf(stderr, "Opening queues\n");
    if ((*mq1 = mq_open(QUEUE_NAME "_1",O_CREAT | ((!retry_status) ? O_EXCL : 0) | O_RDWR , 0600, &attr)) == -1) {
        if (errno == EEXIST && !retry_status) {
            fprintf(stderr, "Trying as secondary\n");
            retry_status = 1;
            SWAP(mqd_t*, mq1, mq2);
            goto queue_open;
        }
        perror("Creating queue error");
        return -1;
    }
    if ((*mq2 = mq_open(QUEUE_NAME "_2",O_CREAT | O_RDWR , 0600, &attr)) == -1) {
        perror("Creating queue error");
        return -1;
    }
    return retry_status;
}

static void fill_data(char * buf, int size) {
    static const char charset[] = "qwertyuiopasdfghjklzxcvbnm1234567890QWERTYUIOPASDFGHJKLZXCVBNM";
    for (int i = 0; i < size; i++) {
        int selected = rand() % (sizeof(charset) - 1);
        buf[i] = charset[selected];
    }
}

int main() {
    srand(time(NULL));

    char buffer[QUEUE_MESSAGE_SIZE];

    mqd_t mq1, mq2;

    int role = open_queues(&mq1, &mq2);

    signal_init();

    int status = 0;

    while (keep_running) {
        unsigned msg_priority;
        fprintf(stderr, "Receiving...\n");
        if (mq_receive(mq1, buffer, QUEUE_MESSAGE_SIZE, &msg_priority) == -1) {
            fprintf(stderr, "Interrupted receive\n");
            if (errno == EINTR) {
                if (!keep_running) continue;
                // send message instead
                fill_data(buffer, MESSAGE_LENGTH);
                buffer[MESSAGE_LENGTH] = '\0';
                fprintf(stderr, "Sending...\n");
                fprintf(stderr, "%s\n", buffer);
                if (mq_send(mq2, buffer, QUEUE_MESSAGE_SIZE, QUEUE_MESSAGE_PRIORITY) == -1) {
                    fprintf(stderr, "Interrupted send\n");
                    if (errno == EINTR) {
                        if (!keep_running) continue;
                        // handle interrupt
                        // ...
                        continue;
                    }
                    perror("cannot send");
                    // return -1;
                    goto cleanup;
                }
                continue;
            }
            perror("cannot receive");
            // return -1;
            goto cleanup;
        }
        fprintf(stderr, "%s\n", buffer);
    }

cleanup:

    if (role == 0) {
        fprintf(stderr, "Cleanup\n");
        if (mq_close(mq1) == -1 || mq_close(mq2) == -1)
            perror("Closing queue error");
        if (mq_unlink(QUEUE_NAME "_1") == -1 || mq_unlink(QUEUE_NAME "_2") == -1)
            perror("Removing queue error");
    } else {
        fprintf(stderr, "Exiting without cleanup\n");
    }

    return status;
}