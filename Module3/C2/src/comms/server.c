#include "server.h"

// #define _GNU_SOURCE // todo review

#include "ipc.h"
#include "utils/fd.h"
#include "utils/epoll.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <inttypes.h>

#include <sys/epoll.h>
#include <sys/signalfd.h>
#include <sys/wait.h>
#include <sys/types.h>

#include <sys/timerfd.h>

#define MAX_EVENTS 64
#define INPUT_SIZE 512

typedef struct Client {
    pid_t pid;
    int read_fd;
    int write_fd;

    char input[sizeof(Message)];
    size_t input_size;

    Message pending;
    int has_pending;
} Client;

static Client *clients[MAX_CLIENTS];

static int epoll_fd = -1;
static int signal_fd = -1;

static volatile sig_atomic_t keep_running = 1;

static void fatal(const char *message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

static int find_client_index(pid_t pid)
{
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i] && clients[i]->pid == pid)
            return i;
    }

    return -1;
}

static void remove_client(int index)
{
    Client *client = clients[index];

    if (!client)
        return;

    printf("Removing client PID=%d\n", client->pid);

    epoll_ctl(
        epoll_fd,
        EPOLL_CTL_DEL,
        client->read_fd,
        NULL
    );

    close(client->read_fd);
    close(client->write_fd);

    clients[index] = NULL;

    free(client);
}

static void terminate_client(int index)
{
    Client *client = clients[index];

    if (!client)
        return;

    pid_t pid = client->pid;

    printf("Terminating client PID=%d\n", pid);

    if (kill(pid, SIGTERM) == -1 && errno != ESRCH)
        perror("kill");

    remove_client(index);

    int status;
    while (waitpid(pid, &status, 0) == -1) {
        if (errno == EINTR)
            continue;

        if (errno != ECHILD) // todo review
            perror("waitpid");

        break;
    }
}

static int send_message(Client *client, Message *msg)
{
    if (client->has_pending) {
        fprintf(stderr,
                "Client PID=%d has an unsent message\n",
                client->pid);
        return -1;
    }

    ssize_t n = write(
        client->write_fd,
        msg,
        sizeof(*msg)
    );

    if (n == (ssize_t)sizeof(*msg))
        return 0;

    if (n == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        client->pending = *msg;
        client->has_pending = 1;

        // if (epoll_modify(
        //         epoll_fd,
        //         client->read_fd,
        //         EPOLLIN | EPOLLRDHUP
        //     ) == -1) {
        //     return -1;
        // }

        /*
         * EPOLLOUT относится к write_fd,
         * поэтому регистрируем его отдельно.
         */
        struct epoll_event ev = {
            .events = EPOLLOUT,
            .data.fd = client->write_fd
        };

        if (epoll_ctl(
                epoll_fd,
                EPOLL_CTL_ADD,
                client->write_fd,
                &ev
            ) == -1) {
            return -1;
        }

        return 0;
    }

    if (n == -1)
        perror("write");

    return -1;
}

static void flush_client(Client *client)
{
    if (!client->has_pending)
        return;

    ssize_t n = write(
        client->write_fd,
        &client->pending,
        sizeof(client->pending)
    );

    if (n == (ssize_t)sizeof(client->pending)) {
        client->has_pending = 0;

        epoll_ctl(
            epoll_fd,
            EPOLL_CTL_DEL,
            client->write_fd,
            NULL
        );

        printf("Message sent to PID=%d\n", client->pid);
        return;
    }

    if (n == -1 &&
        (errno == EAGAIN || errno == EWOULDBLOCK))
        return;

    int index = find_client_index(client->pid);

    if (index != -1)
        terminate_client(index);
}

static void handle_client_message(
    Client *client,
    const Message *msg
)
{
    switch (msg->type) {
        case MSG_STATUS:
            printf("Client PID=%d: ", msg->pid);

            if (msg->status == AVAILABLE) {
                printf("Available\n");
            } else {
                printf("Busy %" PRIu64 " seconds\n",
                       msg->seconds);
            }
            break;

        case MSG_TERMINATED:
            printf("Client PID=%d terminated\n", msg->pid);

            {
                int index = find_client_index(msg->pid);

                if (index != -1)
                    remove_client(index);
            }
            break;

        default:
            printf("Unknown message from PID=%d\n",
                   msg->pid);
            break;
    }
}

static void handle_client_read(Client *client)
{
    for (;;) {
        ssize_t n = read(
            client->read_fd,
            client->input + client->input_size,
            sizeof(Message) - client->input_size
        );

        if (n > 0) {
            client->input_size += (size_t)n;

            if (client->input_size == sizeof(Message)) {
                Message msg;

                memcpy(
                    &msg,
                    client->input,
                    sizeof(msg)
                );

                client->input_size = 0;

                handle_client_message(client, &msg);
            }

            continue;
        }

        if (n == 0) {
            printf("Client PID=%d closed its pipe\n",
                   client->pid);

            int index = find_client_index(client->pid);

            if (index != -1)
                remove_client(index);

            return;
        }

        if (errno == EINTR)
            continue;

        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return;

        perror("read");

        int index = find_client_index(client->pid);

        if (index != -1)
            terminate_client(index);

        return;
    }
}

// void client_loop(int server_read, int server_write)
// {
//     /*
//      * Дочерний процесс не использует серверский epoll.
//      */
//     close(epoll_fd);
//     close(signal_fd);
//
//     /*
//      * Клиент закрывает ненужные концы каналов.
//      * server_read  — сервер читает из этого канала.
//      * server_write — сервер пишет в этот канал.
//      *
//      * Здесь параметры уже являются концами,
//      * предназначенными для общения клиента.
//      */
//
//     // int timer_fd = -1;
//     // int client_epoll = -1;
//     // int client_signal = -1;
//     //
//     // sigset_t mask;
//     // sigemptyset(&mask);
//     // sigaddset(&mask, SIGINT);
//     // sigaddset(&mask, SIGTERM);
//     //
//     // client_signal = signalfd(-1, &mask, SFD_NONBLOCK);
//     //
//     // if (client_signal == -1)
//     //     _exit(EXIT_FAILURE);
//
//     // timer_fd = -1;
//
//     /*
//      * Таймер будет создан ниже.
//      */
//     // extern void client_process(int, int);
//
//     // close(client_signal);
//
//     client_process(server_read, server_write);
//
//     // (void)timer_fd;
//     // (void)client_epoll;
// }

static void create_client(void)
{
    int to_client[2];
    int from_client[2];

    int free_index = -1;

    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (!clients[i]) {
            free_index = i;
            break;
        }
    }

    if (free_index == -1) {
        printf("Maximum number of clients reached\n");
        return;
    }

    if (pipe(to_client) == -1)
        fatal("pipe");

    if (pipe(from_client) == -1)
        fatal("pipe");

    pid_t pid = fork();

    if (pid == -1)
        fatal("fork");

    if (pid == 0) {
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (clients[i]) {
                close(clients[i]->read_fd);
                close(clients[i]->write_fd);
            }
        }

        close(to_client[1]);
        close(from_client[0]);

        // client_loop(to_client[0], from_client[1]);
        client_process(to_client[0], from_client[1]);

        _exit(EXIT_SUCCESS);
    }

    close(to_client[0]);
    close(from_client[1]);

    if (set_nonblocking(to_client[1]) == -1)
        fatal("fcntl");

    if (set_nonblocking(from_client[0]) == -1)
        fatal("fcntl");

    Client *client = calloc(1, sizeof(Client));

    if (!client)
        fatal("calloc");

    client->pid = pid;
    client->read_fd = from_client[0];
    client->write_fd = to_client[1];

    clients[free_index] = client;

    if (epoll_add(
            epoll_fd,
            client->read_fd,
            EPOLLIN | EPOLLRDHUP
        ) == -1) {
        fatal("epoll_ctl");
    }

    printf("Created client PID=%d\n", pid);
}


// static int client_send(
//     int epfd,
//     int fd,
//     const Message *msg
// )
// {
//     for (;;) {
//         ssize_t n = write(fd, msg, sizeof(*msg));
//
//         if (n == sizeof(*msg))
//             return 0;
//
//         if (n == -1 && errno == EINTR)
//             continue;
//
//         if (n == -1 &&
//             (errno == EAGAIN || errno == EWOULDBLOCK)) {
//
//             struct epoll_event ev = {
//                 .events = EPOLLOUT,
//                 .data.fd = fd
//             };
//
//             if (epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev) == -1)
//                 return -1;
//
//             struct epoll_event events[4];
//
//             int count = epoll_wait(epfd, events, 4, -1);
//
//             // todo handle waited event
//
//             if (count == -1) {
//                 if (errno == EINTR)
//                     continue;
//
//                 return -1;
//             }
//
//             epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
//             continue;
//         }
//
//         return -1;
//     }
// }

// typedef struct {
//     Message msg;
//     size_t offset;
//     int pending;
// } OutputBuffer;

static int client_send(
    int epfd,
    int fd,
    // OutputBuffer *out,
    const Message *msg
)
{
    size_t offset = 0;

    ssize_t n = write(fd, msg, sizeof(Message));

    if (n == sizeof(Message)) {
        return 0;
    }

    if (n == -1 && errno == EINTR)
        return n;

    if (n == -1 &&
        (errno == EAGAIN || errno == EWOULDBLOCK)) {

        // struct epoll_event ev = {
        //     .events = EPOLLOUT,
        //     .data.fd = fd
        // };
        //
        // if (epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev) == -1)
        //     return -1;
        //
        // return 0;
        perror("client_send");
        }

    return -1;
}

void client_process(int read_fd, int write_fd)
{
    int epfd = epoll_create1(0);

    if (epfd == -1)
        _exit(EXIT_FAILURE);

    int timer_fd = timerfd_create(
        CLOCK_MONOTONIC,
        TFD_NONBLOCK | TFD_CLOEXEC
    );

    if (timer_fd == -1)
        _exit(EXIT_FAILURE);

    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);

    int sig_fd = signalfd(
        -1,
        &mask,
        SFD_NONBLOCK | SFD_CLOEXEC
    );

    if (sig_fd == -1)
        _exit(EXIT_FAILURE);

    if (set_nonblocking(read_fd) == -1 ||
        set_nonblocking(write_fd) == -1)
        _exit(EXIT_FAILURE);

    struct epoll_event ev;

    ev.events = EPOLLIN | EPOLLRDHUP;
    ev.data.fd = read_fd;

    if (epoll_ctl(epfd, EPOLL_CTL_ADD, read_fd, &ev) == -1)
        _exit(EXIT_FAILURE);

    ev.events = EPOLLIN;
    ev.data.fd = timer_fd;

    if (epoll_ctl(epfd, EPOLL_CTL_ADD, timer_fd, &ev) == -1)
        _exit(EXIT_FAILURE);

    ev.events = EPOLLIN;
    ev.data.fd = sig_fd;

    if (epoll_ctl(epfd, EPOLL_CTL_ADD, sig_fd, &ev) == -1)
        _exit(EXIT_FAILURE);

    printf("Client PID=%d started\n", getpid());

    Status state = AVAILABLE;
    uint64_t remaining = 0;

    char input[sizeof(Message)];
    size_t input_size = 0;

    int keep_running = 1;

    struct epoll_event events[MAX_EVENTS];

    while (keep_running) {
        int count = epoll_wait(
            epfd,
            events,
            MAX_EVENTS,
            -1
        );

        if (count == -1) {
            if (errno == EINTR)
                continue;

            perror("client epoll_wait");
            break;
        }

        for (int i = 0; i < count && keep_running; ++i) {
            int fd = events[i].data.fd;

            if (fd == sig_fd) {
                struct signalfd_siginfo info;

                if (read(sig_fd, &info, sizeof(info)) ==
                    sizeof(info)) {
                    printf("Client PID=%d received signal\n",
                           getpid());

                    keep_running = 0;
                }
            }

            else if (fd == timer_fd) {
                uint64_t expirations;

                if (read(timer_fd, &expirations,
                         sizeof(expirations)) ==
                    sizeof(expirations)) {

                    state = AVAILABLE;
                    remaining = 0;

                    printf("Client PID=%d: Available\n",
                           getpid());
                }
            }

            else if (fd == read_fd) {
                for (;;) {
                    ssize_t n = read(
                        read_fd,
                        input + input_size,
                        sizeof(Message) - input_size
                    );

                    if (n > 0) {
                        input_size += (size_t)n;

                        if (input_size != sizeof(Message))
                            continue;

                        Message msg;

                        memcpy(&msg, input, sizeof(msg));
                        input_size = 0;

                        if (msg.pid != getpid())
                            continue;

                        switch (msg.type) {
                            case MSG_TASK:
                                if (state == BUSY) {
                                    Message response =
                                        make_message(
                                            MSG_STATUS,
                                            getpid(),
                                            remaining,
                                            BUSY
                                        );

                                    if (client_send(
                                            epfd,
                                            write_fd,
                                            &response
                                        ) == -1) {
                                        keep_running = 0;
                                    }

                                    printf(
                                        "Client PID=%d is Busy\n",
                                        getpid()
                                    );
                                } else {
                                    struct itimerspec timer = {0};

                                    timer.it_value.tv_sec =
                                        (time_t)msg.seconds;

                                    if (timerfd_settime(
                                            timer_fd,
                                            0,
                                            &timer,
                                            NULL
                                        ) == -1) {
                                        perror("timerfd_settime");
                                        keep_running = 0;
                                        break;
                                    }

                                    state = BUSY;
                                    remaining = msg.seconds;

                                    // needed - timer with 0 seconds doesn't fire
                                    if (msg.seconds <= 0) {
                                        state = AVAILABLE;
                                        remaining = 0;
                                    } else {
                                        printf(
                                            "Client PID=%d: Busy for %" PRIu64 " seconds\n",
                                            getpid(),
                                            remaining
                                        );
                                    }
                                }
                                break;

                            case MSG_GET_STATUS: {
                                Message response =
                                    make_message(
                                        MSG_STATUS,
                                        getpid(),
                                        remaining,
                                        state
                                    );

                                if (client_send(
                                        epfd,
                                        write_fd,
                                        &response
                                    ) == -1) {
                                    keep_running = 0;
                                }
                                break;
                            }

                            case MSG_QUIT:
                                keep_running = 0;
                                break;

                            default:
                                printf(
                                    "Client PID=%d: "
                                    "Unknown message\n",
                                    getpid()
                                );
                                break;
                        }

                        continue;
                    }

                    if (n == 0) {
                        keep_running = 0;
                        break;
                    }

                    if (errno == EINTR)
                        continue;

                    if (errno == EAGAIN ||
                        errno == EWOULDBLOCK)
                        break;

                    perror("client read");
                    keep_running = 0;
                    break;
                }

                if (events[i].events & (EPOLLHUP | EPOLLRDHUP))
                    keep_running = 0;
            }
        }
    }

    /*
     * Уведомляем сервер о завершении.
     */
    Message msg = make_message(
        MSG_TERMINATED,
        getpid(),
        0,
        state
    );

    client_send(epfd, write_fd, &msg);

    printf("Client PID=%d stopped\n", getpid());

    close(timer_fd);
    close(sig_fd);
    close(epfd);

    close(read_fd);
    close(write_fd);

    _exit(EXIT_SUCCESS);
}


static void process_command(char *line)
{
    char command[64];
    int pid;
    unsigned long long seconds;

    // todo use macro or calculation
    if (sscanf(line, "%63s", command) != 1)
        return;

    if (strcmp(command, "create_driver") == 0) {
        create_client();
    }

    else if (strcmp(command, "send_task") == 0) {
        if (sscanf(line, "%*s %d %llu",
                   &pid, &seconds) != 2) {
            printf("Usage: send_task <pid> <seconds>\n");
            return;
        }

        int index = find_client_index((pid_t)pid);

        if (index == -1) {
            printf("Client PID=%d not found\n", pid);
            return;
        }

        Message msg = make_message(
            MSG_TASK,
            (pid_t)pid,
            (uint64_t)seconds,
            0
        );

        if (send_message(clients[index], &msg) == -1) {
            printf("Failed to send task to PID=%d\n", pid);
            terminate_client(index);
        } else {
            printf("Task sent to PID=%d\n", pid);
        }
    }

    else if (strcmp(command, "get_status") == 0) {
        if (sscanf(line, "%*s %d", &pid) != 1) {
            printf("Usage: get_status <pid>\n");
            return;
        }

        int index = find_client_index((pid_t)pid);

        if (index == -1) {
            printf("Client PID=%d not found\n", pid);
            return;
        }

        Message msg = make_message(
            MSG_GET_STATUS,
            (pid_t)pid,
            0,
            0
        );

        if (send_message(clients[index], &msg) == -1) {
            printf("Failed to request status\n");
            terminate_client(index);
        }
    }

    else if (strcmp(command, "get_drivers") == 0) {
        printf("Registered clients:\n");

        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (!clients[i])
                continue;

            printf("PID=%d: status requested\n",
                   clients[i]->pid);

            Message msg = make_message(
                MSG_GET_STATUS,
                clients[i]->pid,
                0,
                0
            );

            if (send_message(clients[i], &msg) == -1) {
                printf("Communication error with PID=%d\n",
                       clients[i]->pid);

                terminate_client(i);
            }
        }
    }

    else if (strcmp(command, "delete_driver") == 0) {
        int index = -1;

        if (sscanf(line, "%*s %d", &pid) == 1) {
            index = find_client_index((pid_t)pid);
        }
        // else {
        //     /*
        //      * Если PID не указан, удаляем первого клиента.
        //      * Для удаления конкретного клиента используем
        //      * delete_driver <pid>.
        //      */
        //     for (int i = 0; i < MAX_CLIENTS; ++i) {
        //         if (clients[i]) {
        //             index = i;
        //             break;
        //         }
        //     }
        // }

        if (index == -1) {
            printf("No such client\n");
            return;
        }

        terminate_client(index);
    }

    else if (strcmp(command, "quit") == 0) {
        printf("Server shutting down\n");
        keep_running = 0;
    }

    else {
        printf("Unknown command: %s\n", command);
    }
}

static void handle_signal(void)
{
    struct signalfd_siginfo info;

    while (read(signal_fd, &info, sizeof(info)) ==
           sizeof(info)) {
        printf("Server received signal %u\n", info.ssi_signo);
        keep_running = 0;
    }
}

static void cleanup(void)
{
    printf("Cleaning up clients...\n");

    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i])
            terminate_client(i);
    }

    /*
     * Убираем возможных оставшихся завершившихся детей.
     */
    while (waitpid(-1, NULL, 0) > 0) // todo review -1
        ;

    if (signal_fd != -1)
        close(signal_fd);

    if (epoll_fd != -1)
        close(epoll_fd);

    printf("Server stopped\n");
}

int server_loop(void)
{
    sigset_t mask;

    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);

    /*
     * Блокируем сигналы до fork().
     * Дочерние процессы наследуют маску.
     */
    if (sigprocmask(SIG_BLOCK, &mask, NULL) == -1)
        fatal("sigprocmask");

    signal_fd = signalfd(
        -1,
        &mask,
        SFD_NONBLOCK | SFD_CLOEXEC
    );

    if (signal_fd == -1)
        fatal("signalfd");

    epoll_fd = epoll_create1(0);

    if (epoll_fd == -1)
        fatal("epoll_create1");

    if (set_nonblocking(STDIN_FILENO) == -1)
        fatal("fcntl stdin");

    if (epoll_add(epoll_fd, STDIN_FILENO, EPOLLIN) == -1)
        fatal("epoll stdin");

    if (epoll_add(epoll_fd, signal_fd, EPOLLIN) == -1)
        fatal("epoll signal");

    printf("Server started\n");
    printf("Available commands:\n");
    printf("  create_driver\n");
    printf("  send_task <pid> <seconds>\n");
    printf("  get_status <pid>\n");
    printf("  get_drivers\n");
    printf("  delete_driver <pid>\n");
    printf("  quit\n");

    char input[INPUT_SIZE];
    size_t input_size = 0;

    struct epoll_event events[MAX_EVENTS];

    while (keep_running) {
        int count = epoll_wait(
            epoll_fd,
            events,
            MAX_EVENTS,
            -1
        );

        if (count == -1) {
            if (errno == EINTR)
                continue;

            fatal("epoll_wait");
        }

        for (int i = 0; i < count && keep_running; ++i) {
            int fd = events[i].data.fd;

            if (fd == signal_fd) {
                handle_signal();
                continue;
            }

            if (fd == STDIN_FILENO) {
                char buffer[128];

                for (;;) {
                    ssize_t n = read(
                        STDIN_FILENO,
                        buffer,
                        sizeof(buffer)
                    );

                    if (n > 0) {
                        for (ssize_t j = 0; j < n; ++j) {
                            if (buffer[j] == '\n') {
                                input[input_size] = '\0';

                                process_command(input);
                                input_size = 0;

                                if (!keep_running)
                                    break;
                            } else if (
                                input_size < sizeof(input) - 1
                            ) {
                                input[input_size++] = buffer[j];
                            } else {
                                printf("Input too long\n");
                                input_size = 0;
                            }
                        }

                        if (!keep_running)
                            break;

                        continue;
                    }

                    if (n == 0) {
                        // EOF на stdin
                        keep_running = 0;
                        break;
                    }

                    if (errno == EINTR)
                        continue;

                    if (errno == EAGAIN ||
                        errno == EWOULDBLOCK)
                        break;

                    perror("stdin read");
                    keep_running = 0;
                    break;
                }

                continue;
            }

            for (int j = 0; j < MAX_CLIENTS; ++j) {
                Client *client = clients[j];

                if (!client)
                    continue;

                if (fd == client->read_fd) {
                    if (events[i].events &
                        (EPOLLERR | EPOLLHUP)) {
                        printf("Pipe error: PID=%d\n",
                               client->pid);

                        terminate_client(j);
                    } else {
                        handle_client_read(client);
                    }

                    break;
                }

                if (fd == client->write_fd) {
                    if (events[i].events &
                        (EPOLLERR | EPOLLHUP)) {
                        terminate_client(j);
                    } else {
                        flush_client(client);
                    }

                    break;
                }
            }
        }
    }

    cleanup();

    return EXIT_SUCCESS;
}

