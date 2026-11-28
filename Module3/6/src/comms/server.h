#ifndef INC_3_6_IP_H
#define INC_3_6_IP_H

#include <arpa/inet.h>

extern struct sockaddr_in servaddr, cliaddr, broadaddr;
extern socklen_t clilen;

int setup_addr(struct sockaddr_in * sockaddr_in, const char* address, uint16_t port);
int server_init();
int server_recv(char *buf, int len, struct sockaddr * cliaddr, socklen_t * clilen);
int server_send(char *buf, int len, struct sockaddr * cliaddr, socklen_t clilen);
int server_close();

#endif //INC_3_6_IP_H
