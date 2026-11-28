#include "struct.h"

#include <stdio.h>
#include <string.h>

#include "utility.h"

int message_form(char *buf, int buflen, const char *type, char *arg, const void* data, int datalen) {
    int printed = 1 + snprintf(buf, buflen, "%s,%s", type, arg);
    int to_print = 0;
    if (data != NULL) {
        to_print = MIN(buflen-printed, datalen);
        memcpy(buf+printed, data, to_print);
    }
    return printed + to_print;
}
