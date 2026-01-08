// ############## LLM Generated Code Begins ##############
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "ping.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>

static int parse_long(const char *s, long *out) {
    if (!s) return 0;
    char *end = NULL;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0') return 0;
    *out = v;
    return 1;
}

int ping_cmd(const char *pid_str, const char *sig_str) {
    long lpid, lsig;
    if (!parse_long(pid_str, &lpid) || !parse_long(sig_str, &lsig)) {
        puts("Invalid syntax!");
        return -1;
    }

    pid_t pid = (pid_t)lpid;
    int sig = (int)(lsig % 32);
    if (sig < 0) sig += 32;

    if (kill(pid, 0) == -1) {
        puts("No such process found");
        return -1;
    }

    if (kill(pid, sig) == -1) {
        puts("No such process found");
        return -1;
    }

    printf("Sent signal %d to process with pid %d\n", sig, (int)pid);
    return 0;
}
// ############## LLM Generated Code Ends ##############
