#ifndef INC_3_C2_EPOLL_H
#define INC_3_C2_EPOLL_H
#include <stdint.h>

int epoll_add(int epoll_fd, int fd, uint32_t events);
int epoll_modify(int epoll_fd, int fd, uint32_t events);

#endif //INC_3_C2_EPOLL_H
