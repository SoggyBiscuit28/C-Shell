// ############## LLM Generated Code Begins ##############
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "input_parsing.h"

static void skip_ws(const char **pp) {
    const unsigned char *p = (const unsigned char *)*pp;
    while (*p && isspace(*p)) p++;
    *pp = (const char *)p;
}

static int is_special(int c) {
    return c=='|' || c=='&' || c=='<' || c=='>' || c==';' || c=='\0';
}

static int parse_name(const char **pp) {
    const char *p = *pp;
    skip_ws(&p);
    const char *start = p;
    while (*p && !isspace((unsigned char)*p) && !is_special((unsigned char)*p)) {
        p++;
    }
    if (p == start) return 0;
    *pp = p;
    return 1;
}

static int parse_input_redir(const char **pp) {
    const char *p = *pp;
    if (*p != '<') return 0;
    p++;
    skip_ws(&p);
    if (!parse_name(&p)) return 0;
    *pp = p;
    return 1;
}

static int parse_output_redir(const char **pp) {
    const char *p = *pp;
    if (*p != '>') return 0;
    p++;
    if (*p == '>') p++;
    skip_ws(&p);
    if (!parse_name(&p)) return 0;
    *pp = p;
    return 1;
}

static int parse_atomic(const char **pp) {
    const char *p = *pp;
    if (!parse_name(&p)) return 0;
    for (;;) {
        const char *save = p;
        skip_ws(&p);
        if (parse_input_redir(&p))  { continue; }
        if (parse_output_redir(&p)) { continue; }
        if (parse_name(&p))         { continue; }
        p = save;
        break;
    }
    *pp = p;
    return 1;
}

static int parse_cmd_group(const char **pp) {
    const char *p = *pp;
    if (!parse_atomic(&p)) return 0;
    for (;;) {
        const char *save = p;
        skip_ws(&p);
        if (*p == '|') {
            p++;
            if (!parse_atomic(&p)) return 0;
            continue;
        }
        p = save;
        break;
    }
    *pp = p;
    return 1;
}

static int parse_shell(const char **pp) {
    const char *p = *pp;
    skip_ws(&p);
    if (!parse_cmd_group(&p)) return 0;

    for (;;) {
        const char *save = p;
        skip_ws(&p);
        if (*p == '&' || *p == ';') {
            char sep = *p;
            const char *q = p + 1;
            skip_ws(&q);
            if (!parse_cmd_group(&q)) {
                if (sep == '&') {
                    p = save;
                    break;
                }
                // (trailing ; is invalid)
                return 0;
            }
            p = q;
            continue;
        }
        p = save;
        break;
    }

    skip_ws(&p);
    if (*p == '&') {
        p++;
        skip_ws(&p);
    }

    *pp = p;
    return 1;
}

//API?
int ip_is_blank(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

int ip_validate_shell_cmd(const char *s) {
    if (!s) return 1;
    const char *p = s;
    skip_ws(&p);
    if (*p == '\0') return 1;
    if (!parse_shell(&p)) return 0;
    skip_ws(&p);
    return *p == '\0';
}

int check_syntax(const char *s) {
    if (ip_validate_shell_cmd(s)) {
        return 0;
    }
    printf("Invalid Syntax!\n");
    return 1;
}
// ############## LLM Generated Code Ends ##############