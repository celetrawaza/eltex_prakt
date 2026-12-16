#ifndef INC_3_C2_SERVER_H
#define INC_3_C2_SERVER_H

void client_loop(int server_read, int server_write);
void client_process(int read_fd, int write_fd);
int server_loop(void);

#endif //INC_3_C2_SERVER_H
