#include "roles.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// #include <stc/common.h>
// #define T Floats, float  // Container type (name, element type)
// #include <stc/vec.h>     // "instantiate" the desired container type

// 1. Define the inner vector first
#define T Subscribers, pid_t, c_use_eq
#include <stc/vec.h>

// 2. Define the map with Subscribers as the value type
#define i_implement
#include <stc/cstr.h>

#define T SubscriberTable, cstr, Subscribers, (c_pro_key)
#define i_valboxed Subscribers
#include <stc/hmap.h>

// #include "struct/linked_list.h"
// #include "struct/linked_map.h"

#define MSG_SEND_SIZE 10

static int queue_perms = 0666;
static struct msgbuf msg;

// Async-signal-safe flag
static volatile sig_atomic_t keep_running = 1;

void signal_handle(int sig) {
    (void)sig; // Suppress unused parameter warning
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

static inline int min(int a, int b) { return a < b ? a : b; }
static inline int pid_t_cmp(pid_t *a, pid_t *b) {return *a-*b;}

struct subscriber {
    pid_t pid;
    char *topic;
};

// static LinkedList *table_get_or_make(LinkedMap *table, char* topic) {
//     LinkedList *out;
//     out = LinkedMap_get(table, topic, (comparator_t)strcmp);
//     if (out == NULL) {
//         out = LinkedList_create();
//         LinkedMap_set(table, strdup(topic), out, (comparator_t)strcmp);
//     }
//     return out;
// }

void role_broker(key_t qid_key) {
    int qid;
    // check if queue doesn't exist
    qid = msgget(qid_key, IPC_CREAT | queue_perms);
    fprintf(stderr, "Get queue - (%s)\n", strerror(errno));
    if (qid == -1) {
        perror("msgget");
    }

    // LinkedMap *subscriber_table = LinkedMap_create();
    SubscriberTable table = {0};

    fprintf(stderr, "Starting broker\n");

    ssize_t received;
    do {
        received = msgrcv(qid, &msg, MSG_MTEXT_SIZE, 1, 0);
        if (received == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("msgrcv");
            break;
        }
        printf("%s\n", msg.mtext);
        // tokenize
        size_t line_length = strcspn(msg.mtext, "\n");
        msg.mtext[line_length] = '\0';
        char* token = strtok(msg.mtext, ",");
        // get args - pid
        token = strtok(NULL, ",");
        pid_t pid = atoi(token);
        // check message type
        if (CMP_TYPE(msg.mtext, MSG_SEND)) {
            // get args - subscribers
            token = strtok(NULL, ",");
            // LinkedList *subscribers = LinkedMap_get(subscriber_table, token, (comparator_t)strcmp);
            // SubscriberTable_value* entry = SubscriberTable_insert(&table, cstr_from(token));
            SubscriberTable_value* entry = SubscriberTable_get_mut(&table, token);

            if (entry == NULL) {
                fprintf(stderr, "send: no subscribers for topic '%s'\n", token);
                continue;
            }
            // send
            // for (LinkedListNode *node = subscribers->head; node != NULL; node = node->next) {
            for (c_each(item, Subscribers, entry->second)) {
                // pid_t target = *(pid_t*)(node->data);
                pid_t target = *item.ref;
                struct msgbuf msg_send;
                msg_send.mtype = target;
                int printed = snprintf(msg_send.mtext, MSG_MTEXT_SIZE, "%s,%d,%s\n", MSG_DELIVER, target, token);
                int to_print = min(MSG_MTEXT_SIZE-printed, MSG_MTEXT_SIZE-line_length-1);
                memcpy(msg_send.mtext+printed, msg.mtext+line_length+1, to_print);
                int sent = msgsnd(qid, &msg_send, MSG_MTEXT_SIZE, 0);
                if (sent <= 0) {
                    fprintf(stderr, "msgsnd: %s\n", strerror(errno));
                }
            }
            continue;
        }
        if (CMP_TYPE(msg.mtext, MSG_SUBSCRIBE)) {
            // get args - subscribers
            token = strtok(NULL, ",");
            // LinkedList *subscribers = table_get_or_make(subscriber_table, token);
            SubscriberTable_result res = SubscriberTable_insert(&table, cstr_from(token), (Subscribers){0});
            // pid_t *subscriber = malloc(sizeof(pid_t));
            // *subscriber = pid;
            // LinkedList_insert(subscribers, subscriber);
            Subscribers_push_back(&res.ref->second, pid);
            continue;
        }
        if (CMP_TYPE(msg.mtext, MSG_UNSUBSCRIBE)) {
            // get args - subscribers
            token = strtok(NULL, ",");
            // LinkedList *subscribers = LinkedMap_get(subscriber_table, token, (comparator_t)strcmp);
            // if (subscribers == NULL) {
            //     fprintf(stderr, "unsubscribe: no subscribers for topic '%s'\n", token);
            //     continue;
            // }
            SubscriberTable_value* entry = SubscriberTable_get_mut(&table, token);

            if (entry == NULL) {
                fprintf(stderr, "unsubscribe: no unsubscribers for topic '%s'\n", token);
                continue;
            }

            // LinkedListNode *node = LinkedList_any(subscribers, &pid, (comparator_t)pid_t_cmp);
            // if (node == NULL) {
            //     continue;
            // }
            // LinkedList_unlink(subscribers, node);
            // free(node->data);
            // LinkedListNode_destroy(node);
            for (Subscribers_iter it = Subscribers_begin(&entry->second); it.ref != NULL; ) {
                if (*it.ref == pid) {
                    it = Subscribers_erase_at(&entry->second, it); // Erases node and returns next valid iterator
                } else {
                    Subscribers_next(&it);
                }
            }

            continue;
        }
    } while (keep_running);

    fprintf(stderr, "Over (%s)\n", strerror(errno));

    if (msgctl(qid, IPC_RMID, NULL) == -1) {
        perror("msgctl IPC_RMID");
    }

    fprintf(stderr, "Remqueue (%s)\n", strerror(errno));

    // cleanup
    // for (LinkedListNode *node = subscriber_table->head; node != NULL; node = node->next) {
    //     MapNode *map_node = node->data;
    //     free(map_node->key);
    //     LinkedList *subscribers = map_node->value;
    //     for (LinkedListNode *node_sub = subscribers->head; node_sub != NULL; node_sub = node_sub->next) {
    //         free(node_sub->data);
    //     }
    //     LinkedList_destroy(subscribers);
    // }
    // LinkedMap_destroy(subscriber_table);
    SubscriberTable_drop(&table);
}

static void fill_data(char * buf, int size) {
    static const char charset[] = "qwertyuiopasdfghjklzxcvbnm1234567890QWERTYUIOPASDFGHJKLZXCVBNM";
    for (int i = 0; i < size; i++) {
        int selected = rand() % (sizeof(charset) - 1);
        buf[i] = charset[selected];
    }
}

void role_publisher(key_t qid_key, char *topic) {
    int qid;
    // check if queue exists
    qid = msgget(qid_key, queue_perms);
    if (qid == -1) {
        perror("msgget");
        return;
    }

    srand(time(NULL));

    msg.mtype = 1;
    pid_t pid = getpid();
    fprintf(stderr, "Started publisher\n");
    while (keep_running) {
        int written = snprintf(msg.mtext, MSG_MTEXT_SIZE, "%s,%d,%s\n", MSG_SEND, pid, topic);
        if (written < MSG_MTEXT_SIZE) {
            char *buf = msg.mtext+written;
            int payload_size = min(MSG_MTEXT_SIZE-written-1, MSG_SEND_SIZE);
            fill_data(buf, payload_size);
            buf[payload_size] = '\0';
        }
        printf("%s\n", msg.mtext);
        int sent = msgsnd(qid, &msg, MSG_MTEXT_SIZE, 0);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("msgsnd");
            break;
        }
        sleep(3);
    }
    fprintf(stderr, "Over\n");
}

void role_subscriber(key_t qid_key, char* topic) {
    int qid;
    // check if queue exists
    qid = msgget(qid_key, queue_perms);
    if (qid == -1) {
        perror("msgget");
    }

    int sent;
    pid_t pid = getpid();

    fprintf(stderr, "Started subscriber\n");
    // subscribe
    msg.mtype = 1;
    snprintf(msg.mtext, MSG_MTEXT_SIZE, "%s,%d,%s\n", MSG_SUBSCRIBE, pid, topic);
    fprintf(stderr, "Sending:\n%s\n", msg.mtext);
    sent = msgsnd(qid, &msg, MSG_MTEXT_SIZE, 0);
    if (sent < 0) {
        if (errno == EINTR) {
            goto quit;
        }
        perror("msgsnd");
        return;
    }
    // listen
    while (keep_running) {
        int received = msgrcv(qid, &msg, MSG_MTEXT_SIZE, pid, 0);
        if (received == -1) {
            if (errno == EINTR) {
                // goto quit;
                continue;
            }
            perror("msgrcv");
            break;
        }
        printf("%s\n", msg.mtext);
    }
    // unsubscribe
    msg.mtype = 1;
    snprintf(msg.mtext, MSG_MTEXT_SIZE, "%s,%d,%s\n", MSG_UNSUBSCRIBE, pid, topic);
    fprintf(stderr, "Sending:\n%s\n", msg.mtext);
    sent = msgsnd(qid, &msg, MSG_MTEXT_SIZE, 0);
    if (sent < 0) {
        perror("msgsnd");
        if (errno == EINTR) {
            goto quit;
        }
        return;
    }
quit:
    fprintf(stderr, "Over\n");
}
