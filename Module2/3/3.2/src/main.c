#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "model/ip.h"

static long emulate(in_addr_t gateway, in_addr_t subnet, long n) {
    long matching = 0;
    for (int i = 0; i < n; i++) {
        in_addr_t incoming = ip_addr_random();
        matching += ip_check_network(gateway, subnet, incoming);
    }
    return matching;
}

int main(int argc, char *argv[]) {
    static const char* const ERROR_ARGS = "Неверные параметры.\n";
    if (argc < 2) {
        fprintf(stderr, "%s", ERROR_ARGS);
        return 1;
    }
    srandom(time(NULL));
    in_addr_t gateway = ip_addr_random();
    in_addr_t netmask = ip_addr_random();
    long n = strtol(argv[1], NULL, 10);
    if (argc >= 3) {
        // netmask = ip_mask_make(strtol(argv[2], NULL, 10));
        netmask = ip_addr_parse(argv[2]);
    }
    if (argc >= 4) {
        gateway = ip_addr_parse(argv[3]);
    }
    long matches = emulate(gateway, netmask, n);
    fprintf(stdout, "Пакетов принято:\t%ld (%lf%%)\n", matches, (double)matches * 100 / n);
    fprintf(stdout, "Пакетов отклонено:\t%ld (%lf%%)\n", n-matches, (double)(n-matches) * 100 / n);
    return 0;
}
