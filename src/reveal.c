// ############## LLM Generated Code Begins ##############
#include "reveal.h"
#include "hop.h"
#include <dirent.h>
#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static char g_home[PATH_MAX];
static int  g_home_set = 0;

static void strlcpy0(char *dst, const char *src, size_t n) {
    if (!n) return;
    size_t i = 0;
    for (; i + 1 < n && src[i]; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

static int is_flag_token(const char *t) {
    if (!t || t[0] != '-') return 0;
    if (t[1] == '\0') return 0;
    for (const char *p = t + 1; *p; ++p) {
        if (*p != 'a' && *p != 'l') return -1;
    }
    return 1;
}

static int resolve_special_path(const char *arg, char *out, size_t outn) {
    if (!arg || !*arg) {
        char cwd[PATH_MAX];
        if (!getcwd(cwd, sizeof cwd)) return 0;
        strlcpy0(out, cwd, outn);
        return 1;
    }
    if (strcmp(arg, "~") == 0) {
        if (!g_home_set) {
            char cwd[PATH_MAX];
            if (!getcwd(cwd, sizeof cwd)) return 0;
            strlcpy0(out, cwd, outn);
        } else {
            strlcpy0(out, g_home, outn);
        }
        return 1;
    }
    if (strcmp(arg, ".") == 0) {
        char cwd[PATH_MAX];
        if (!getcwd(cwd, sizeof cwd)) return 0;
        strlcpy0(out, cwd, outn);
        return 1;
    }
    if (strcmp(arg, "..") == 0) {
        char cwd[PATH_MAX];
        if (!getcwd(cwd, sizeof cwd)) return 0;
        size_t len = strlen(cwd);
        if (len == 0) return 0;
        while (len > 1 && cwd[len-1] == '/') { cwd[--len] = '\0'; }
        while (len > 1 && cwd[len-1] != '/') { cwd[--len] = '\0'; }
        if (len > 1 && cwd[len-1] == '/') { cwd[len-1] = '\0'; }
        if (cwd[0] == '\0') { cwd[0] = '/'; cwd[1] = '\0'; }
        strlcpy0(out, cwd, outn);
        return 1;
    }
    if (strcmp(arg, "-") == 0) {
        extern int hop_prev_is_set(void);
        extern int hop_get_prev(char *buf, size_t bufn);
        if (!hop_prev_is_set()) {
            return 0;
        }
        char prev[PATH_MAX];
        if (!hop_get_prev(prev, sizeof prev)) {
            return 0;
        }
        strlcpy0(out, prev, outn);
        return 1;
    }
    strlcpy0(out, arg, outn);
    return 1;
}

static int cmp_strptr(const void *a, const void *b) {
    const char * const *sa = (const char * const *)a;
    const char * const *sb = (const char * const *)b;
    return strcmp(*sa, *sb);//ascii sorting
}

void reveal_init(const char *shell_home_abs) {
    if (shell_home_abs && *shell_home_abs) {
        strlcpy0(g_home, shell_home_abs, sizeof g_home);
        g_home_set = 1;
    } else {
        g_home_set = 0;
        g_home[0] = '\0';
    }
}

static int list_dir(const char *path, int flag_a, int flag_l) {
    DIR *d = opendir(path);
    if (!d) {
        puts("No such directory!");
        return 1;
    }

    size_t cap = 64, n = 0;
    char **names = (char**)malloc(cap * sizeof(*names));
    if (!names) { closedir(d); return 1; }
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        const char *name = de->d_name;
        if (!flag_a && name[0] == '.') continue;
        // if (flag_a && (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)) continue;
        size_t len = strlen(name);
        char *copy = (char*)malloc(len + 1);
        if (!copy) {
            for (size_t i = 0; i < n; ++i) free(names[i]);
            free(names);
            closedir(d);
            return 1;
        }
        memcpy(copy, name, len + 1);
        if (n == cap) {
            size_t ncap = cap * 2;
            char **tmp = (char**)realloc(names, ncap * sizeof(*tmp));
            if (!tmp) {
                for (size_t i = 0; i < n; ++i) free(names[i]);
                free(names);
                closedir(d);
                return 1;
            }
            names = tmp;
            cap = ncap;
        }
        names[n++] = copy;
    }
    closedir(d);

    qsort(names, n, sizeof(char*), cmp_strptr);

    if (flag_l) {
        for (size_t i = 0; i < n; ++i) {
            puts(names[i]);
        }
    } else {
        for (size_t i = 0; i < n; ++i) {
            printf("%s%s", names[i], (i + 1 < n ? " " : ""));
        }
        puts("");
    }

    for (size_t i = 0; i < n; ++i) free(names[i]);
    free(names);
    return 1;
}

int reveal_run_argv(int argc, char **argv) {
    int flag_a = 0, flag_l = 0;
    const char *arg_token = NULL;

    for (int i = 1; i < argc; ++i) {
        const char *t = argv[i];
        if (t[0] == '-' && t[1] != '\0') {
            int f = is_flag_token(t);
            if (f == -1) { puts("reveal: Invalid Syntax!"); return 1; }
            if (f == 1) {
                for (const char *p = t + 1; *p; ++p) {
                    if (*p == 'a') flag_a = 1;
                    else if (*p == 'l') flag_l = 1;
                }
                continue;
            }
        }
        if (arg_token) { puts("reveal: Invalid Syntax!"); return 1; }
        arg_token = t;
    }

    char target[PATH_MAX];
    if (!resolve_special_path(arg_token, target, sizeof target)) {
        puts("No such directory!");
        return 1;
    }
    return list_dir(target, flag_a, flag_l);
}


int try_handle_reveal(const char *line) {
    if (!line) return 0;
    for (const char *q = line; *q; ++q) {
        if (*q == '|' || *q == '<' || *q == '>') return 0;
    }

    char buf[4096];
    size_t ln = strlen(line);
    if (ln >= sizeof(buf)) ln = sizeof(buf)-1;
    memcpy(buf, line, ln); buf[ln] = '\0';

    char *saveptr = NULL;
    char *tok = strtok_r(buf, " \t\r\n", &saveptr);
    if (!tok) return 0;
    if (strcmp(tok, "reveal") != 0) return 0;

    int flag_a = 0, flag_l = 0;
    const char *arg_token = NULL;

    int want_redirect = 0, append = 0;
    char *redir_path = NULL;

    for (;;) {
        char *t = strtok_r(NULL, " \t\r\n", &saveptr);
        if (!t) break;

        if (strcmp(t, ">") == 0 || strcmp(t, ">>") == 0) {
            if (want_redirect) { puts("reveal: Invalid Syntax!"); return 1; }
            append = (t[1] == '>');
            char *fname = strtok_r(NULL, " \t\r\n", &saveptr);
            if (!fname) { puts("reveal: Invalid Syntax!"); return 1; }
            redir_path = fname;
            want_redirect = 1;
            continue;
        }

        int f = is_flag_token(t);
        if (f == 1) {
            for (char *p = t + 1; *p; ++p) {
                if (*p == 'a') flag_a = 1;
                else if (*p == 'l') flag_l = 1;
            }
            continue;
        } else if (f == -1) {
            puts("reveal: Invalid Syntax!");
            return 1;
        }

        if (arg_token) { puts("reveal: Invalid Syntax!"); return 1; }
        arg_token = t;
    }

    char target[PATH_MAX];
    if (!resolve_special_path(arg_token, target, sizeof target)) {
        puts("No such directory!");
        return 1;
    }

    int saved = -1, fd = -1;
    if (want_redirect) {
        saved = dup(STDOUT_FILENO);
        fd = open(redir_path, O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0644);
        if (fd < 0) {
            puts("Unable to create file for writing");
            if (saved >= 0) { dup2(saved, STDOUT_FILENO); close(saved); }
            return 1;
        }
        dup2(fd, STDOUT_FILENO);
    }

    int rc = list_dir(target, flag_a, flag_l);

    if (want_redirect) {
        fflush(stdout);
        if (fd >= 0) close(fd);
        if (saved >= 0) { dup2(saved, STDOUT_FILENO); close(saved); }
    }
    return rc;
}
// ############## LLM Generated Code Ends ##############
