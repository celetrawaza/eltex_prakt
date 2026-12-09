#ifndef INC_3_7_SIGNALS_H
#define INC_3_7_SIGNALS_H

#include <signal.h>

extern volatile sig_atomic_t keep_running;

int setup_signals(void);

#endif //INC_3_7_SIGNALS_H
