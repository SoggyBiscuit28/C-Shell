// ############## LLM Generated Code Begins ##############
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "ctrl.h"
#include "fg_bg.h"

#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <stdatomic.h>

static _Atomic pid_t g_fg_pgid = 0;

static void sig_handler_int(int signo) {
    (void)signo;
    pid_t pg = atomic_load(&g_fg_pgid);
    if (pg > 0) {
        kill(-pg, SIGINT);
    }
}

static void sig_handler_tstp(int signo) {
    (void)signo;
    pid_t pg = atomic_load(&g_fg_pgid);
    if (pg > 0) {
        kill(-pg, SIGTSTP);
    }
}

void ctrl_init(void) {
    struct sigaction sa = {0};

    sa.sa_handler = sig_handler_int;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);

    sa.sa_handler = sig_handler_tstp;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa, NULL);
}

void ctrl_set_foreground_pgid(pid_t pgid) {
    atomic_store(&g_fg_pgid, pgid);
}

void ctrl_clear_foreground_pgid(void) {
    atomic_store(&g_fg_pgid, 0);
}

pid_t ctrl_get_foreground_pgid(void) {
    return atomic_load(&g_fg_pgid);
}

__attribute__((noreturn)) void ctrl_handle_eof_and_exit(void) {
    jobs_kill_all(SIGKILL);
    puts("logout");
    _exit(0);
}
// ############## LLM Generated Code Ends ##############