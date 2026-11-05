#ifndef INC_3_1_IP_H
#define INC_3_1_IP_H
#include <stdbool.h>
#include <arpa/inet.h>

in_addr_t ip_addr_parse(const char* ip);
in_addr_t ip_mask_make(size_t prefix);
in_addr_t ip_addr_random();

bool ip_check_network(in_addr_t gateway, in_addr_t netmask, in_addr_t incoming);

#endif //INC_3_1_IP_H
