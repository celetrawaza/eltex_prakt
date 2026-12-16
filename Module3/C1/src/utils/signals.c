#include "signals.h"

#include <string.h>

volatile sig_atomic_t keep_running = 1;

static void signal_handler(int signal_number)
{
    (void)signal_number;
    keep_running = 0;
}

int setup_signals(void)
{
    struct sigaction action;

    memset(&action, 0, sizeof(action));

    action.sa_handler = signal_handler;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) < 0)
        return -1;

    if (sigaction(SIGTERM, &action, NULL) < 0)
        return -1;

    return 0;
}