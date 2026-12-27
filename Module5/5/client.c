#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <unistd.h>

#define PROTO 31
#define BUFSIZE 1024
static struct sockaddr_nl
    local = { .nl_family = AF_NETLINK, .nl_pid = 0, .nl_groups = 0 },
    peer = { .nl_family = AF_NETLINK, .nl_pid = 0, .nl_groups = 0 };
static struct iovec vec;
static int sock_fd;
static struct msghdr msg;
static struct nlmsghdr *hdr = NULL;

static void close_socket() {
    int status;
    if ((status = close(sock_fd) < 0)) {
        fprintf(stderr, "Error closing socket\n");
        exit(1);
    }
    if (hdr) {
        free(hdr);
        hdr = NULL;
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Expected message as args\n");
        return 1;
    }
    int status = 0;
    sock_fd = socket(AF_NETLINK, SOCK_RAW, PROTO);
    if (sock_fd < 0) {
        fprintf(stderr, "Error opening socket\n");
        return -1;
    }
    local.nl_pid = getpid();

    hdr = calloc(1, NLMSG_SPACE(BUFSIZE));
    hdr->nlmsg_len = NLMSG_SPACE(BUFSIZE);
    hdr->nlmsg_pid = getpid();
    hdr->nlmsg_flags = 0;
    strncpy(NLMSG_DATA(hdr), argv[1], BUFSIZE);

    vec = (struct iovec){ .iov_base = hdr, .iov_len = hdr->nlmsg_len };
    msg = (struct msghdr){
        .msg_name = &peer, .msg_namelen = sizeof(peer),
        .msg_iov = &vec,   .msg_iovlen = 1
    };

    if ((status = bind(sock_fd, (struct sockaddr *)&local, sizeof(local))) < 0) {
        fprintf(stderr, "Error binding socket\n");
        close_socket();
        return status;
    }

    if ((status = sendmsg(sock_fd, &msg, 0)) < 0) {
        fprintf(stderr, "Error sending message\n");
        close_socket();
        return status;
    }

    if ((status = recvmsg(sock_fd, &msg, 0)) < 0) {
        fprintf(stderr, "Error receiving message\n");
        close_socket();
        return status;
    }
    printf("Received message payload: %s\n", (char *)NLMSG_DATA(hdr));

    close_socket();
    return 0;
}
