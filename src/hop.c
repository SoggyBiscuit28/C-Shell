// ############## LLM Generated Code Begins ##############
#include "hop.h"

#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
//home is the directory where the code started
static char g_home[PATH_MAX];
static char g_prev[PATH_MAX];
static int  g_prev_set = 0;

void hop_init(void) {
    if (!getcwd(g_home, sizeof g_home)) {
        g_home[0] = '\0';
    }
    g_prev_set = 0;
    g_prev[0] = '\0';
}

static int hop_chdir_to(const char *target) {
    char cur[PATH_MAX];
    if (!getcwd(cur, sizeof cur)) {
        if (chdir(target) != 0) {
            puts("No such directory!");
            return 0;
        }
        return 1;
    }

    if (chdir(target) != 0) {
        puts("No such directory!");
        return 0;
    }

    strncpy(g_prev, cur, sizeof g_prev - 1);
    g_prev[sizeof g_prev - 1] = '\0';
    g_prev_set = 1;
    return 1;
}

static int hop_run(int argc, char **argv) {
    if (argc == 0) {
        if (g_home[0] != '\0') (void)hop_chdir_to(g_home);
        return 1;
    }

    for (int i = 0; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "~") == 0) {
            if (g_home[0] != '\0') (void)hop_chdir_to(g_home);
            continue;
        }

        if (strcmp(arg, ".") == 0) {
            continue;
        }

        if (strcmp(arg, "..") == 0) {
            (void)hop_chdir_to("..");
            continue;
        }

        if (strcmp(arg, "-") == 0) {
            if (g_prev_set) {
                char cur[PATH_MAX];
                if (getcwd(cur, sizeof cur) && chdir(g_prev) == 0) {
                    char tmp[PATH_MAX];
                    strncpy(tmp, g_prev, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                    strncpy(g_prev, cur,  sizeof g_prev - 1); g_prev[sizeof g_prev - 1] = '\0';
                    (void)tmp;
                } else {
                    puts("No such directory!");
                }
            }
            continue;
        }

        (void)hop_chdir_to(arg);
    }
    return 1;
}

static int line_has_seps(const char *s) {
    for (const unsigned char *p = (const unsigned char*)s; *p; ++p) {
        if (*p == ';' || *p == '&' || *p == '|') return 1;
    }
    return 0;
}

int try_handle_hop(const char *line) {
    if (!line) return 0;

    while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\n') line++;

    if (line_has_seps(line)) return 0;
    char buf[1025];
    size_t n = 0;
    while (line[n] && n + 1 < sizeof buf) { buf[n] = line[n]; n++; }
    buf[n] = '\0';

    char *saveptr = NULL;
    char *tok = strtok_r(buf, " \t\r\n", &saveptr);
    if (!tok) return 0;

    if (strcmp(tok, "hop") != 0) return 0;

    char *argv[128];
    int argc = 0;
    while (argc < (int)(sizeof argv / sizeof argv[0])) {
        char *t = strtok_r(NULL, " \t\r\n", &saveptr);
        if (!t) break;
        argv[argc++] = t;
    }

    (void)hop_run(argc, argv);
    return 1;
}

int hop_prev_is_set(void) {
    return g_prev_set ? 1 : 0;
}

int hop_get_prev(char *buf, size_t bufn) {
    if (!g_prev_set || !buf || bufn == 0) return 0;
    size_t i = 0;
    while (i + 1 < bufn && g_prev[i]) { buf[i] = g_prev[i]; ++i; }
    buf[i] = '\0';
    return 1;
}
// ############## LLM Generated Code Ends ##############
