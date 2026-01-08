// ############## LLM Generated Code Begins ##############
#include "../include/prompt.h"

#include <unistd.h>
#include <pwd.h>
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

int print_identity(void) {
    char host[256];
    if (gethostname(host, sizeof(host)) != 0)
        return 1;

    const char *user = NULL;
    struct passwd *pw = getpwuid(geteuid());
    if (pw && pw->pw_name) user = pw->pw_name;
    if (!user) user = getlogin();
    if (!user) user = getenv("USER");
    if (!user) user = "unknown";

    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof cwd)) {
        int n = printf("<%s@%s:~> ", user, host);
        fflush(stdout);
        return (n >= 0) ? 0 : 1;
    }

    static int home_set = 0;
    static char home[PATH_MAX];
    if (!home_set) {
        size_t len = sizeof(home) - 1;
        size_t i = 0;
        for (; cwd[i] && i < len; i++) home[i] = cwd[i];
        home[i] = '\0';
        home_set = 1;
    }

    int n;
    if (strcmp(cwd, home) == 0) {
        n = printf("<%s@%s:~> ", user, host);
    } else {
        size_t hlen = 0;
        while (home[hlen]) hlen++;
        if (hlen > 0 &&
            strncmp(cwd, home, hlen) == 0 &&
            cwd[hlen] == '/') {
            n = printf("<%s@%s:~%s> ", user, host, cwd + hlen);
        } else {
            n = printf("<%s@%s:%s> ", user, host, cwd);
        }
    }

    fflush(stdout);
    return (n >= 0) ? 0 : 1;
}
// ############## LLM Generated Code Ends ##############
    