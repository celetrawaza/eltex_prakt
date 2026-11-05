#include "ip.h"

#include <stdlib.h>

bool ip_check_network(in_addr_t gateway, in_addr_t netmask, in_addr_t incoming) {
    in_addr_t network_gateway = gateway & netmask;
    in_addr_t network_incoming = incoming & netmask;
    if (network_gateway != network_incoming) {
        return false;
    }
    return true;
}

in_addr_t ip_addr_parse(const char *ip) {
    return inet_network(ip); // just because it returns in host order
}

in_addr_t ip_mask_make(size_t prefix) {
    return ~(~((in_addr_t)0) >> prefix);
}

in_addr_t ip_addr_random() {
    return ((in_addr_t)random() << 16) | ((in_addr_t)random() & 0xFFFF);
}
