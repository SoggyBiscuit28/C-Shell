// ############## LLM Generated Code Begins ##############
#include "log.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <unistd.h>
#include <ctype.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define LOG_MAX 15
#define LOG_FILENAME ".osn_shell_log"

static char g_home[PATH_MAX];
static int  g_home_set = 0;
static char g_hist_path[PATH_MAX];

static void strlcpy0(char *dst, const char *src, size_t n) {
    if (!n) return;
    size_t i = 0;
    for (; i + 1 < n && src[i]; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

static void rstrip_newline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = '\0';
}

static char **read_history(size_t *out_n) {
    *out_n = 0;
    FILE *f = fopen(g_hist_path, "r");
    if (!f) return NULL;
    size_t cap = 16, n = 0;
    char **vec = (char**)malloc(cap * sizeof(*vec));
    if (!vec) { fclose(f); return NULL; }

    char line[8192];
    while (fgets(line, sizeof line, f)) {
        rstrip_newline(line);
        size_t len = strlen(line);
        char *s = (char*)malloc(len + 1);
        if (!s) { break; }
        memcpy(s, line, len + 1);
        if (n == cap) {
            size_t ncap = cap * 2;
            char **tmp = (char**)realloc(vec, ncap * sizeof(*tmp));
            if (!tmp) { break; }
            vec = tmp; cap = ncap;
        }
        vec[n++] = s;
    }
    fclose(f);
    *out_n = n;
    return vec;
}

static void free_vec(char **v, size_t n) {
    if (!v) return;
    for (size_t i = 0; i < n; ++i) free(v[i]);
    free(v);
}

static int write_history(char **v, size_t n) {
    FILE *f = fopen(g_hist_path, "w");
    if (!f) return 0;
    for (size_t i = 0; i < n; ++i) {
        fputs(v[i], f);
        fputc('\n', f);
    }
    fclose(f);
    return 1;
}

static void sk_ws(const char **pp){
    const unsigned char *q=(const unsigned char*)(*pp);
    while(*q && (*q==' '||*q=='\t'||*q=='\n'||*q=='\r')) ++q;
    *pp=(const char*)q;
}
static int is_spec_char(int c){
    return c=='|'||c=='&'||c=='<'||c=='>'||c==';'||c=='\0';
}
static int parse_name_tok(const char **pp){
    const char *q=*pp;
    sk_ws(&q);
    const char *start=q;
    while(*q && !isspace((unsigned char)*q) && !is_spec_char((unsigned char)*q)) ++q;
    if(q==start) return 0;
    *pp=q; return 1;
}
static int first_name_is_log(const char **pp){
    const char *q=*pp;
    sk_ws(&q);
    const char *nm=q;
    if(!parse_name_tok(&q)) return 0;
    size_t len=(size_t)(q-nm);
    if(len==3 && strncmp(nm,"log",3)==0) return 1;
    for(;;){
        const char *save=q; sk_ws(&q);
        if(*q=='<'){ ++q; parse_name_tok(&q); continue; }
        if(*q=='>'){ ++q; if(*q=='>') ++q; parse_name_tok(&q); continue; }
        if(parse_name_tok(&q)) continue;
        q=save; break;
    }
    *pp=q;
    return 0;
}
static int any_atomic_name_is_log(const char *s){
    const char *p=s;
    sk_ws(&p);
    for(;;){
        if(first_name_is_log(&p)) return 1;
        for(;;){
            const char *save=p; sk_ws(&p);
            if(*p=='|'){
                ++p;
                if(first_name_is_log(&p)) return 1;
                continue;
            }
            p=save; break;
        }
        sk_ws(&p);
        if(*p=='&' || *p==';'){ ++p; continue; }
        break;
    }
    return 0;
}

void log_init(const char *shell_home_abs) {
    if (shell_home_abs && *shell_home_abs) {
        g_home_set = 1;
        strlcpy0(g_home, shell_home_abs, sizeof g_home);
    } else {
        g_home_set = 0;
        g_home[0] = '\0';
    }
    if (g_home_set) {
        size_t L = strlen(g_home), F = strlen(LOG_FILENAME);
        if (L + 1 + F < sizeof g_hist_path) {
            memcpy(g_hist_path, g_home, L);
            if (L == 0 || g_hist_path[L-1] != '/') g_hist_path[L++] = '/';
            memcpy(g_hist_path + L, LOG_FILENAME, F + 1);
        } else {
            strlcpy0(g_hist_path, LOG_FILENAME, sizeof g_hist_path);
        }
    } else {
        strlcpy0(g_hist_path, LOG_FILENAME, sizeof g_hist_path);
    }
}

//API?
void log_maybe_record(const char *shell_cmd) {
    if (!shell_cmd || !*shell_cmd) return;

    if (any_atomic_name_is_log(shell_cmd)) return;

    size_t n = 0;
    char **hist = read_history(&n);
    if (n > 0 && strcmp(hist[n-1], shell_cmd) == 0) {
        free_vec(hist, n);
        return;
    }

    size_t new_n = n + 1;
    char **new_hist = (char**)malloc((new_n > LOG_MAX ? LOG_MAX : new_n) * sizeof(*new_hist));
    size_t start = (new_n > LOG_MAX) ? (new_n - LOG_MAX) : 0;
    size_t idx = 0;
    for (size_t i = start; i < n; ++i) {
        new_hist[idx++] = hist[i];
        hist[i] = NULL;
    }
    size_t len = strlen(shell_cmd);
    char *copy = (char*)malloc(len + 1);
    if (!copy) {
        free_vec(hist, n);
        for (size_t i = 0; i < idx; ++i) free(new_hist[i]);
        free(new_hist);
        return;
    }
    memcpy(copy, shell_cmd, len + 1);
    new_hist[idx++] = copy;

    write_history(new_hist, idx);

    free_vec(hist, n);
    for (size_t i = 0; i < idx; ++i) free(new_hist[i]);
    free(new_hist);
}

static int parse_positive_int(const char *s, long *out) {
    if (!s || !*s) return 0;
    char *end = NULL;
    long v = strtol(s, &end, 10);
    if (*end != '\0' || v <= 0) return 0;
    *out = v;
    return 1;
}

int try_handle_log(const char *line, char *exec_buf, size_t exec_buf_sz) {
    if (!line) return 0;
    for (const char *q = line; *q; ++q) {
        if (*q == '|' || *q == '<' || *q == '>') return 0;
    }
    char buf[4096];
    size_t ln = strlen(line);
    if (ln >= sizeof(buf)) ln = sizeof(buf)-1;
    memcpy(buf, line, ln);
    buf[ln] = '\0';

    char *save = NULL;
    char *tok = strtok_r(buf, " \t\r\n", &save);
    if (!tok) return 0;
    if (strcmp(tok, "log") != 0) return 0;

    char *arg1 = strtok_r(NULL, " \t\r\n", &save);
    if (!arg1) {
        size_t n = 0;
        char **hist = read_history(&n);
        for (size_t i = 0; i < n; ++i) puts(hist[i]);
        free_vec(hist, n);
        return 1;
    }
    if (strcmp(arg1, "purge") == 0) {
        if (strtok_r(NULL, " \t\r\n", &save)) {
            puts("Invalid Syntax!");
            return 1;
        }
        FILE *f = fopen(g_hist_path, "w");
        if (f) fclose(f);
        return 1;
    }
    if (strcmp(arg1, "execute") == 0) {
        char *arg2 = strtok_r(NULL, " \t\r\n", &save);
        if (!arg2 || strtok_r(NULL, " \t\r\n", &save)) {
            puts("Invalid Syntax!");
            return 1;
        }
        long idx = 0;
        if (!parse_positive_int(arg2, &idx)) {
            puts("Invalid Syntax!");
            return 1;
        }
        size_t n = 0;
        char **hist = read_history(&n);
        if (n == 0) { free_vec(hist, n); return 1; }
        if ((size_t)idx < 1 || (size_t)idx > n) {
            free_vec(hist, n);
            puts("Invalid Syntax!");
            return 1;
        }
        const char *cmd = hist[n - (size_t)idx];
        if (exec_buf && exec_buf_sz > 0) {
            strlcpy0(exec_buf, cmd, exec_buf_sz);
        }
        free_vec(hist, n);
        return 2;
    }

    puts("Invalid Syntax!");
    return 1;
}
// ############## LLM Generated Code Ends ##############
