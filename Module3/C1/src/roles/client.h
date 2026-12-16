#ifndef INC_3_7_CLIENT_H
#define INC_3_7_CLIENT_H
#include <stdint.h>

int client_run(const char *address, uint16_t port, const char *peer_address, uint16_t peer_port);

#endif //INC_3_7_CLIENT_H
