#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
// #include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <net/if.h>
#include <netinet/ether.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <sys/ioctl.h>

#define BUFFER_SIZE 65536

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

int main() {
    int sockfd = -1;
    unsigned char buffer[BUFFER_SIZE];
    struct sockaddr_in source_addr;
    socklen_t addr_len = sizeof(source_addr);

    // 1. Create a raw socket for UDP
    // sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP);
    sockfd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_IP));
    if (sockfd < 0) {
        perror("Socket creation failed (are you root?)");
        return 1;
    }

    // BINDING

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, "lo", IFNAMSIZ - 1);

    // Get interface index
    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) == -1) {
        perror("SIOCGIFINDEX");
        goto cleanup;
    }

    // Bind socket to the interface
    struct sockaddr_ll sll;
    memset(&sll, 0, sizeof(sll));
    sll.sll_family   = AF_PACKET;
    sll.sll_ifindex  = ifr.ifr_ifindex;
    sll.sll_protocol = htons(ETH_P_ALL);

    if (bind(sockfd, (struct sockaddr *)&sll, sizeof(sll)) == -1) {
        perror("bind");
        goto cleanup;
    }

    char drain_buf[2048];
    while (recv(sockfd, drain_buf, sizeof(drain_buf), MSG_DONTWAIT) > 0) {
        // Discard pre-bind frames
    }

    // CAPTURE

    printf("Listening for raw UDP packets...\n");

    while (keep_running) {
        // 2. Receive the raw packet (includes IP + UDP headers + payload)
        ssize_t packet_len = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&source_addr, &addr_len);
        if (packet_len < 0) {
            if (errno == EINTR) continue;
            perror("recvfrom failed");
            break;
        }

        struct ethhdr *eth_header = (struct ethhdr *)buffer;
        unsigned int eth_header_len = sizeof(struct ethhdr); // always 14 bytes

        if (packet_len < eth_header_len + sizeof(struct iphdr)) {
            continue;
        }

        // 3. Parse the IP header
        struct iphdr *ip_header = (struct iphdr *)(buffer + eth_header_len);
        // IP header length is stored in 32-bit words, multiply by 4 for bytes
        unsigned int ip_header_len = ip_header->ihl * 4;

        // Ensure the packet is large enough to hold IP + UDP headers
        if (packet_len < eth_header_len + ip_header_len + sizeof(struct udphdr)) {
            continue;
        }

        if (ip_header->protocol != IPPROTO_UDP) continue;

        // 4. Parse the UDP header (located right after the IP header)
        struct udphdr *udp_header = (struct udphdr *)(buffer + eth_header_len + ip_header_len);
        unsigned int udp_header_len = sizeof(struct udphdr); // Always 8 bytes

        // 5. Locate the payload
        unsigned char *payload = buffer + eth_header_len + ip_header_len + udp_header_len;
        unsigned int payload_len = packet_len - (eth_header_len + ip_header_len + udp_header_len);

        // Print packet details
        // printf("Packet from %s:%d -> Port %d | Payload (%d bytes): %.*s\n",
        //        inet_ntoa(source_addr.sin_addr),
        //        ntohs(udp_header->source),
        //        ntohs(udp_header->dest),
        //        payload_len,
        //        payload_len,
        //        payload);
#define IPBUFSIZE 100
        char srcbuf[IPBUFSIZE], dstbuf[IPBUFSIZE];
        struct sockaddr_in src = {0}, dst = {0};
        src.sin_family = AF_INET;
        src.sin_addr.s_addr = ip_header->saddr;
        dst.sin_family = AF_INET;
        dst.sin_addr.s_addr = ip_header->daddr;

        // Convert both to strings (pass pointer to .sin_addr)
        inet_ntop(AF_INET, &(src.sin_addr), srcbuf, INET_ADDRSTRLEN);
        inet_ntop(AF_INET, &(dst.sin_addr), dstbuf, INET_ADDRSTRLEN);

        printf(
            "Frame from MAC %s IP %s:%d -> Port %s:%d | Payload (%d bytes)\n",
            ether_ntoa((const struct ether_addr*)&eth_header->h_source),
            srcbuf, ntohs(udp_header->source),
            dstbuf, ntohs(udp_header->dest),
            payload_len
        );
    }

cleanup:
    close(sockfd);
    return 0;
}