#ifndef INC_3_6_STRUCT_H
#define INC_3_6_STRUCT_H

#define PEER_AD "peer"
#define PEER_OVER "over"
#define PEER_DATA "data"

#define CMP_TYPE(text, type) (strncmp((text), (type), strlen(type)) == 0)

int message_form(char *buf, int buflen, const char *type, char *arg, const void* data, int datalen);

#endif //INC_3_6_STRUCT_H
