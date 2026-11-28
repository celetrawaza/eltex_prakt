#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define i_implement
#include <stc/cstr.h>
#include <stc/algorithm.h>
#define T Peers, cstr, (c_pro_key)
#include <stc/hset.h>

#include "comms/server.h"
#include "comms/struct.h"

#define BROADCAST_IP "127.255.255.255"

#define APP_PORT 51000
#define BUFSIZE 1000
#define MSGSIZE 10

static char buf1[BUFSIZE];
static char buf2[BUFSIZE];

// Signal handling
static volatile sig_atomic_t keep_running = 1;
void signal_handle(int sig) {
    if (sig == SIGTERM) keep_running = 0;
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

static void fill_data(char * buf, int size) {
    static const char charset[] = "qwertyuiopasdfghjklzxcvbnm1234567890QWERTYUIOPASDFGHJKLZXCVBNM";
    for (int i = 0; i < size; i++) {
        int selected = rand() % (sizeof(charset) - 1);
        buf[i] = charset[selected];
    }
}

static void get_input(char *buf, int len) {
    fill_data(buf, len-1);
    buf[len-1] = '\0';
}

static char peer[BUFSIZE];

static void show_peers(Peers *peers) {
    printf("Peer list:");
    for (c_each_ref(s, Peers, *peers)) {
        printf("\t%s", cstr_str(s));
    }
    printf("\n");
}

int main(int argc, char* argv[]) {
    srand(time(NULL));
    get_input(peer, MSGSIZE); // name this peer
    int message_length;

    if (argc < 2) {
        if (setup_addr(&servaddr, "0.0.0.0", APP_PORT) <= 0) {
            return -1;
        }
    } else {
        if (setup_addr(&servaddr, argv[1], APP_PORT) <= 0) {
            return -1;
        }
    }
    inet_ntop(AF_INET, &servaddr.sin_addr, buf2, BUFSIZE);
    fprintf(stderr, "Listening on %s port %u\n", buf2, ntohs(servaddr.sin_port));

    if (argc < 3) {
        setup_addr(&broadaddr, BROADCAST_IP, APP_PORT);
    } else {
        setup_addr(&broadaddr, argv[2], APP_PORT);
    }
    inet_ntop(AF_INET, &broadaddr.sin_addr, buf2, BUFSIZE);
    fprintf(stderr, "Broadcasting to %s port %u\n", buf2, ntohs(broadaddr.sin_port));

    signal_init();
    if (server_init() < 0) {
        perror("server_init");
        return -1;
    }

    Peers peers = {0};

    fprintf(stderr, "Advertising\n");
    message_length = message_form(buf1, BUFSIZE, PEER_AD, peer, NULL, 0);
    if (server_send(buf1, message_length, (struct sockaddr *)&broadaddr, sizeof(broadaddr)) < 0) {
        if (errno != EINTR) {
            perror("server_send");
            goto cleanup;
        }
        if (!keep_running) goto cleanup;
    }

    // inet_ntop(AF_INET, &broadaddr.sin_addr, buf2, BUFSIZE);
    // fprintf(stderr, "Broadaddrdebug: %s port %u\n", buf2, ntohs(broadaddr.sin_port));

    while(keep_running) {
        /* Основной цикл обслуживания*/
        fprintf(stderr, "Receiving...\n");
        ssize_t n;
        if ((n = server_recv(buf1, BUFSIZE, (struct sockaddr *) &cliaddr, &clilen)) < 0) {
            if (errno != EINTR) {
                perror("server_recv");
                goto cleanup;
            }
            if (!keep_running) break;

            fprintf(stderr, "Sending instead\n");
            get_input(buf2, MSGSIZE);
            message_length = message_form(buf1, BUFSIZE, PEER_DATA, peer, buf2, strlen(buf2)+1);

            if (server_send(buf1, message_length, (struct sockaddr *)&broadaddr, sizeof(broadaddr)) < 0) {
                if (errno != EINTR) {
                    perror("server_send");
                    goto cleanup;
                }
                if (!keep_running) break;

                continue;
            }
        }
        /* Печатаем принятый текст на экране */
        printf("%s\n", buf1);
        // Parsing
        if (CMP_TYPE(buf1, PEER_AD)) {
            printf("Register peer %s\n", buf1 + strlen(PEER_AD)+1);
            Peers_emplace(&peers, buf1 + strlen(PEER_AD)+1);

            static const char greeting[] = "hello!";
            message_length = message_form(buf1, BUFSIZE, PEER_DATA, peer, greeting, strlen(greeting)+1);
            if (server_send(buf1, message_length, (struct sockaddr *)&broadaddr, sizeof(broadaddr)) < 0) {
                if (errno != EINTR) {
                    perror("server_send");
                    goto cleanup;
                }
                if (!keep_running) goto cleanup;
            }
        } else if (CMP_TYPE(buf1, PEER_OVER)) {
            printf("Unregister peer %s\n", buf1 + strlen(PEER_OVER)+1);
            Peers_erase(&peers, buf1 + strlen(PEER_OVER)+1);
        } else if (CMP_TYPE(buf1, PEER_DATA)) {
            printf("Data received from: %s\n", buf1 + strlen(PEER_DATA)+1);
            printf("Data itself: %s\n", buf1 + strlen(buf1)+1); // warning
            Peers_emplace(&peers, buf1 + strlen(PEER_AD)+1);
        }
        show_peers(&peers);
        /* Уходим ожидать новую датаграмму*/
    }

    fprintf(stderr, "Announcing over\n");
    message_length = message_form(buf1, BUFSIZE, PEER_OVER, peer, NULL, 0);
    if (server_send(buf1, message_length, (struct sockaddr *)&broadaddr, sizeof(broadaddr)) < 0) {
        if (errno != EINTR) {
            perror("server_send");
            goto cleanup;
        }
        if (!keep_running) goto cleanup;
    }

cleanup:
    fprintf(stderr, "Quit\n");
    Peers_drop(&peers);
    server_close();
    return 0;
}
