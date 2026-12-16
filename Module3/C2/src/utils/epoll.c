#include "epoll.h"

#include <sys/epoll.h>

int epoll_add(int epoll_fd, int fd, uint32_t events)
{
    struct epoll_event ev = {
        .events = events,
        .data.fd = fd
    };

    return epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &ev);
}

int epoll_modify(int epoll_fd, int fd, uint32_t events)
{
    struct epoll_event ev = {
        .events = events,
        .data.fd = fd
    };

    return epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &ev);
}
