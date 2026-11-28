#include "server.h"

#include <errno.h>
#include <stdio.h>
#include <strings.h>
#include <arpa/inet.h>
#include <unistd.h>

int sockfd = -1; /* Дескриптор сокета */
/* Структуры для адресов сервера и клиента */
struct sockaddr_in servaddr;
struct sockaddr_in cliaddr;
struct sockaddr_in broadaddr;
/* Переменные для различных длин и количества символов */
// static ssize_t n;
socklen_t clilen;

int server_init() {
    int opt = 1;
    if (sockfd >= 0) {
        errno = EEXIST;
        return -1;
    }
    int status = 0;
    // // структура для адреса broadcast
    // bzero(&broadaddr, sizeof(broadaddr));
    // broadaddr.sin_family = AF_INET;
    // broadaddr.sin_port = servaddr.sin_port;
    // // broadaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    // if ((status = inet_pton(AF_INET, BROADCAST_IP, &broadaddr.sin_addr)) <= 0) {
    //     perror("inet_pton failed");
    //     // close(sockfd);
    //     // exit(EXIT_FAILURE);
    //     return status;
    // }

    /* Заполняем структуру для адреса сервера */
    // done in main
    /* Создаем UDP сокет */
    if((sockfd = socket(PF_INET, SOCK_DGRAM, 0)) < 0){
        perror(NULL); /* Печатаем сообщение об ошибке */
        // exit(1);
        return sockfd;
    }
    // Разрешить broadcast
    if ((status = setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &opt, sizeof(opt))) < 0) {
        perror("setsockopt(SO_BROADCAST) failed");
        server_close();
        // close(sockfd);
        // exit(EXIT_FAILURE);
        return status;
    }
    // Разрешить много процессов на один порт
    if ((status = setsockopt(sockfd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt))) < 0) {
        perror("setsockopt(SO_REUSEPORT) failed");
        server_close();
        // close(sockfd);
        // exit(EXIT_FAILURE);
        return status;
    }
    // Разрешить много процессов на один адрес
    if ((status = setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) < 0) {
        perror("setsockopt(SO_REUSEADDR) failed");
        server_close();
        // close(sockfd);
        // exit(EXIT_FAILURE);
        return status;
    }
    /* Настраиваем адрес сокета */
    if((status = bind(sockfd, (struct sockaddr *) &servaddr, sizeof(servaddr))) < 0){
        perror(NULL);
        server_close();
        // exit(1);
        return status;
    }
    return status;
}

int server_recv(char *buf, int len, struct sockaddr * cliaddr, socklen_t * clilen) {
    /* Ожидаем прихода запроса от клиента и читаем его */
    // todo check why len-1
    ssize_t n;
    if((n = recvfrom(sockfd, buf, len-1, 0, cliaddr, clilen)) < 0) {
        if (errno == EINTR) return n;
        perror(NULL);
        server_close();
        // exit(1);
        return n;
    }
    return n;
}

int server_send(char *buf, int len, struct sockaddr * cliaddr, socklen_t clilen) {
    ssize_t n;
    if((n = sendto(sockfd, buf, len, 0, cliaddr, clilen)) < 0) {
        if (errno == EINTR) return n;
        perror(NULL);
        server_close();
        // exit(1);
        return n;
    }
    return n;
}

int server_close() {
    fprintf(stderr, "Closing socket %d\n", sockfd);
    int status = 0;
    status += close(sockfd);
    return status;
}

int setup_addr(struct sockaddr_in * sockaddr_in, const char* address, uint16_t port) {
    bzero(sockaddr_in, sizeof(*sockaddr_in));
    sockaddr_in->sin_family = AF_INET;
    sockaddr_in->sin_port = htons(port);
    // in_addr_t fallback_listen_addr = INADDR_ANY;
    // servaddr.sin_addr.s_addr = htonl(fallback_listen_addr);
    int res = inet_pton(AF_INET, address, &sockaddr_in->sin_addr);
    // if (res <= 0) servaddr.sin_addr.s_addr = htonl(fallback_listen_addr);
    return res;
}
