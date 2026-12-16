#include "net.h"

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

#include "utils/debug.h"

#define BUFLEN 1550

struct sockaddr_in my_addr;
static char packet[BUFLEN];
static int sock = -1;

int peer_compare(struct sockaddr_in peer1, struct sockaddr_in peer2) {
    fprintf(stderr, "Comparing peers\n");
    fprintf(stderr, "\tAddr 1: %s %hu\n", inet_ntoa(peer1.sin_addr), ntohs(peer1.sin_port));
    fprintf(stderr, "\tAddr 2: %s %hu\n", inet_ntoa(peer2.sin_addr), ntohs(peer2.sin_port));
    if (peer1.sin_addr.s_addr != peer2.sin_addr.s_addr) return -1;
    fprintf(stderr, "\tAddresses equal\n");
    if (peer1.sin_port != peer2.sin_port) return -1;
    fprintf(stderr, "\tPorts equal\n");
    return 0;
}

int parse_peer(struct sockaddr_in* peer, const char *ip, uint16_t port) {
    memset(peer, 0, sizeof(*peer));
    peer->sin_family = AF_INET;
    peer->sin_port = htons(port);

    int result;
    if ((result = inet_pton(AF_INET, ip, &peer->sin_addr)) != 1) {
        fprintf(stderr, "Invalid IPv4 address %s: %s (%d)\n", ip, strerror(errno), result);
        return -1;
    }
    return 0;
}

int create_socket(const char *address, uint16_t port)
{
    sock = socket(AF_INET, SOCK_RAW, IPPROTO_UDP);

    if (sock < 0) {
        perror("socket");
        return -1;
    }

    int reuse = 1;

    if (setsockopt(
        sock,
        SOL_SOCKET,
        SO_REUSEADDR,
        &reuse,
        sizeof(reuse)
    ) < 0) {
        perror("setsockopt");
        close(sock);
        return -1;
    }

    parse_peer(&my_addr, address, port);
    fprintf(stderr, "\tParsed my address as %s %hu\n", inet_ntoa(my_addr.sin_addr), ntohs(my_addr.sin_port));

    if (bind(
        sock,
        (struct sockaddr *)&my_addr,
        sizeof(my_addr)
    ) < 0) {
        perror("bind");
        close(sock);
        return -1;
    }
    char drain_buf[2048];
    while (recv(sock, drain_buf, sizeof(drain_buf), MSG_DONTWAIT) > 0) {
        // Discard pre-bind frames
    }

    return sock;
}


static int send_all(struct sockaddr_in dest_addr, const void *buffer, size_t length)
{
    const char *ptr = packet;
    size_t sent = 0;

    fprintf(stderr, "Forming header\n");

    memset(packet, 0, sizeof(packet));
    // 2. Указатели на UDP-заголовок и данные
    struct udphdr *udph = (struct udphdr *)packet;
    char *data = packet + sizeof(struct udphdr);
    size_t payload_len = length;
    memcpy(data, buffer, payload_len);
    size_t packet_size = sizeof(struct udphdr) + length;
    // 3. Заполняем UDP-заголовок (8 байт)
    udph->source = my_addr.sin_port; // Порт отправителя
    udph->dest   = dest_addr.sin_port;  // Порт получателя
    udph->len    = htons(packet_size);
    udph->check  = 0;            // 0 = отключить проверку контрольной суммы в IPv4

    fprintf(stderr, "Check dst port: %hu\n", ntohs(dest_addr.sin_port));
    fprintf(stderr, "Header dump:\n");
    dump_hex_simple(ptr, sizeof(struct udphdr));
    fprintf(stderr, "Sending\n");
    while (sent < packet_size) {
        ssize_t result = sendto(sock, ptr + sent, packet_size - sent, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));

        fprintf(stderr, "Sent with result %d\n", (int)result);
        if (result < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (result == 0)
            return -1;

        sent += result;
    }

    return 0;
}

static int recv_all(struct sockaddr_in *src_addr, void *buffer, size_t length)
{
    while (1) {
        socklen_t sl = sizeof(struct sockaddr_in);
        ssize_t len = recvfrom(sock, packet, sizeof(packet), 0, (struct sockaddr *)src_addr, &sl);
        if (len < 0) {
            perror("recvfrom");
            return len;
        }

        // 1. Извлекаем IP-заголовок
        struct iphdr *iph = (struct iphdr *)packet;
        unsigned int iphdr_len = iph->ihl * 4;

        // if (iph->saddr != my_addr.sin_addr.s_addr) {
        //     return -2;
        // }

        // Проверка целостности минимальной длины (IP + UDP)
        if (len < iphdr_len + sizeof(struct udphdr)) continue;

        // 2. Смещаемся к UDP-заголовку
        struct udphdr *udph = (struct udphdr *)(packet + iphdr_len);

        if (udph->uh_dport != my_addr.sin_port) {
            return -2;
        };

        fprintf(stderr, "Received frame for myself\n");
        fprintf(stderr, "Sender port: %hu\n", ntohs(udph->uh_sport));

        // 3. Смещаемся к данным
        char *payload = packet + iphdr_len + sizeof(struct udphdr);
        int payload_len = len - (iphdr_len + sizeof(struct udphdr));

        fprintf(stderr, "Payload dump:\n");
        dump_hex_simple(payload, payload_len);

        struct in_addr src_ip = { .s_addr = iph->saddr };
        struct in_addr dst_ip = { .s_addr = iph->daddr };

        // if (dst_ip.s_addr != my_addr.sin_addr.s_addr) {
        //     return -1;
        // }
        // if (udph->uh_dport != my_addr.sin_port) {
        //     return -1;
        // }

        memcpy(buffer, payload, payload_len);

        // copy peer port
        fprintf(stderr, "Pointer: %p\n", src_addr);
        src_addr->sin_port = udph->uh_sport;
        return 0;
    }

    return 0;
}

int send_message(
    struct sockaddr_in dest_addr,
    uint8_t type,
    const void *data,
    uint32_t length
)
{
    if (length > MAX_MESSAGE_SIZE) {
        errno = EMSGSIZE;
        return -1;
    }

    char buffer[BUFLEN];
    size_t idx = 0;
    memcpy(buffer+idx, &type, sizeof(type));
    idx += sizeof(type);
    memcpy(buffer+idx, &length, sizeof(length));
    idx += sizeof(length);
    memcpy(buffer+idx, data, length);
    idx += length;

    fprintf(stderr, "Sending message\n");

    if (send_all(dest_addr, buffer, idx) < 0) return -1;

    return 0;
}

int recv_message(
    struct sockaddr_in *src_addr,
    uint8_t *type,
    void *data,
    uint32_t *length
)
{
    uint32_t network_length;

    char buffer[BUFLEN];
    int got = recv_all(src_addr, buffer, sizeof(buffer));
    // fprintf(stderr, "Got %d\n", got);
    if (got == -2) return -2;
    if (got < 0) return -1;
    int idx = 0;

    memcpy(type, buffer+idx, sizeof(*type));
    idx += sizeof(*type);
    memcpy(length, buffer+idx, sizeof(*length));
    idx += sizeof(*length);

    fprintf(stderr, "Message type %" PRIu8 " length %" PRIu32 "\n", *type, *length);

    // if (*length > MAX_MESSAGE_SIZE) {
    //     errno = EMSGSIZE;
    //     return -1;
    // }

    memcpy(data, buffer+idx, *length);
    idx += *length;

    fprintf(stderr, "Data dump\n");
    dump_hex_simple(data, *length);

    return 0;
}
