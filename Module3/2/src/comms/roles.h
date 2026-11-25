#ifndef INC_3_2_ROLES_H
#define INC_3_2_ROLES_H

#include <sys/msg.h>

#define MSG_SEND "send"
#define MSG_SUBSCRIBE "subscribe"
#define MSG_UNSUBSCRIBE "unsubscribe"
#define MSG_DELIVER "deliver"

#define MSG_MTEXT_SIZE 200

#define CMP_TYPE(text, type) (strncmp((text), (type), strlen(type)) == 0)

struct msgbuf {
    long mtype;
    char mtext[MSG_MTEXT_SIZE];
};

int signal_init();
void role_broker(key_t qid_key);
void role_publisher(key_t qid_key, char *topic);
void role_subscriber(key_t qid_key, char *topic);

#endif //INC_3_2_ROLES_H
