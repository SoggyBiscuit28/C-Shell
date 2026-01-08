// ############## LLM Generated Code Begins ##############
#include "prompt.h"
#include "input_parsing.h"
#include "hop.h"
#include "reveal.h"
#include "log.h"
#include "c_exec.h"
#include "d_exec.h"
#include "activities.h"
#include "ping.h"
#include "ctrl.h"
#include "fg_bg.h"
#include <unistd.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ctype.h>


int main(void) {
    hop_init();

    char shell_home[PATH_MAX];
    if (!getcwd(shell_home, sizeof shell_home)) {
        shell_home[0] = '\0';
    }
    reveal_init(shell_home);
    log_init(shell_home);
    cexec_init();
    dexec_init();
    jobs_init();
    ctrl_init();

    while (6 != 9) {
        char *input = (char*)malloc(sizeof(char) * 1025);
        if (!input) { perror("malloc"); return 1; }
        // dexec_poll_bg();
        jobs_poll();
        if (print_identity() != 0) {
            perror("identity");
            printf("Identity error found\n");
            free(input);
            return 1;
        }

        // scanf(" %[^\n]", input);
        if (!fgets(input, 1025, stdin)) {
            ctrl_handle_eof_and_exit();
        }
        size_t L = strlen(input);
        if (L && (input[L-1] == '\n' || input[L-1] == '\r')) input[L-1] = '\0';

        dexec_poll_bg();

        if (!check_syntax(input)) {

            int handled = 0;
            int should_log_original = 1;
            char execbuf[4096];
            
            if (!handled) {
                const char *s = input;
                while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') ++s;
                const char *t1 = s; while (*s && !isspace((unsigned char)*s)) ++s; size_t n1 = (size_t)(s - t1);
                while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') ++s;
                const char *t2 = s; while (*s && !isspace((unsigned char)*s)) ++s; size_t n2 = (size_t)(s - t2);
                while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') ++s;
                const char *t3 = s; while (*s && !isspace((unsigned char)*s)) ++s; size_t n3 = (size_t)(s - t3);
                const char *rest = s; while (*rest==' '||*rest=='\t'||*rest=='\r'||*rest=='\n') ++rest;

                if (n1==3 && strncmp(t1,"log",3)==0 &&
                    n2==7 && strncmp(t2,"execute",7)==0 &&
                    n3>0  && *rest!='\0') {
                    char mini[128], recalled[4096];
                    snprintf(mini, sizeof mini, "log execute %.*s", (int)n3, t3);
                    int lr = try_handle_log(mini, recalled, sizeof recalled);
                    if (lr == 2) {
                        char combined[8192];
                        snprintf(combined, sizeof combined, "%s%s", recalled, rest);
                        dexec_run_shell_cmd(combined);
                        handled = 1;
                        should_log_original = 0;
                    }
                }
            }

            if (!handled) handled = try_handle_hop(input);

            if (!handled) handled = try_handle_reveal(input);

            if (!handled) {
                char tmp[4096]; strncpy(tmp, input, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                if (t0 && strcmp(t0, "activities") == 0) {
                    char *t1 = strtok_r(NULL, " \t\r\n", &sp);
                    if (!t1) {
                        activities_cmd();
                    } else if (strcmp(t1, ">") == 0 || strcmp(t1, ">>") == 0) {
                        int append = (t1[1] == '>');
                        char *path  = strtok_r(NULL, " \t\r\n", &sp);
                        char *extra = strtok_r(NULL, " \t\r\n", &sp);
                        if (!path || extra) {
                            puts("Invalid syntax!");
                        } else {
                            int saved = dup(STDOUT_FILENO);
                            int fd = open(path, O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0644);
                            if (fd < 0) {
                                puts("Unable to create file for writing");
                                if (saved >= 0) { dup2(saved, STDOUT_FILENO); close(saved); }
                            } else {
                                dup2(fd, STDOUT_FILENO);
                                activities_cmd();
                                fflush(stdout);
                                close(fd);
                                if (saved >= 0) { dup2(saved, STDOUT_FILENO); close(saved); }
                            }
                        }
                    } else {
                        puts("Invalid syntax!");
                    }
                    handled = 1;
                }
            }

            if (!handled) {
                char tmp[4096]; strncpy(tmp, input, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                if (t0 && strcmp(t0, "ping") == 0) {
                    char *a1 = strtok_r(NULL, " \t\r\n", &sp);
                    char *a2 = strtok_r(NULL, " \t\r\n", &sp);
                    char *a3 = strtok_r(NULL, " \t\r\n", &sp);
                    if (!a1 || !a2 || a3) puts("Invalid syntax!");
                    else (void)ping_cmd(a1, a2);
                    handled = 1;
                }
            }

            if (!handled) {
                char tmp[4096]; strncpy(tmp, input, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                if (t0 && strcmp(t0, "fg") == 0) {
                    char *a1 = strtok_r(NULL, " \t\r\n", &sp);
                    char *a2 = strtok_r(NULL, " \t\r\n", &sp);
                    if (a2) puts("Invalid syntax!");
                    else    (void)fg_cmd(a1);
                    handled = 1;
                }
            }

            if (!handled) {
                char tmp[4096]; strncpy(tmp, input, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                if (t0 && strcmp(t0, "bg") == 0) {
                    char *a1 = strtok_r(NULL, " \t\r\n", &sp);
                    char *a2 = strtok_r(NULL, " \t\r\n", &sp);
                    if (a2) puts("Invalid syntax!");
                    else    (void)bg_cmd(a1);
                    handled = 1;
                }
            }

            if (!handled) {
                int lr = try_handle_log(input, execbuf, sizeof execbuf);
                if (lr == 1) {
                    handled = 1;
                } else if (lr == 2) {
                    handled = 1;
                    should_log_original = 0;
                    if (!check_syntax(execbuf)) {
                        int h2 = 0;

                        if (!h2) h2 = try_handle_hop(execbuf);
                        if (!h2) h2 = try_handle_reveal(execbuf);

                        if (!h2) {
                            char tmp[4096]; strncpy(tmp, execbuf, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                            char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                            if (t0 && strcmp(t0, "activities") == 0) {
                                char *t1 = strtok_r(NULL, " \t\r\n", &sp);
                                if (!t1) {
                                    activities_cmd();
                                } else if (strcmp(t1, ">") == 0 || strcmp(t1, ">>") == 0) {
                                    int append = (t1[1] == '>');
                                    char *path  = strtok_r(NULL, " \t\r\n", &sp);
                                    char *extra = strtok_r(NULL, " \t\r\n", &sp);
                                    if (!path || extra) {
                                        puts("Invalid syntax!");
                                    } else {
                                        int saved = dup(STDOUT_FILENO);
                                        int fd = open(path, O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0644);
                                        if (fd < 0) {
                                            puts("Unable to create file for writing");
                                            if (saved >= 0) { dup2(saved, STDOUT_FILENO); close(saved); }
                                        } else {
                                            dup2(fd, STDOUT_FILENO);
                                            activities_cmd();
                                            fflush(stdout);
                                            close(fd);
                                            if (saved >= 0) { dup2(saved, STDOUT_FILENO); close(saved); }
                                        }
                                    }
                                } else {
                                    puts("Invalid syntax!");
                                }
                                h2 = 1;
                            }
                        }

                        if (!h2) {
                            char tmp[4096]; strncpy(tmp, execbuf, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                            char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                            if (t0 && strcmp(t0, "ping") == 0) {
                                char *a1 = strtok_r(NULL, " \t\r\n", &sp);
                                char *a2 = strtok_r(NULL, " \t\r\n", &sp);
                                char *a3 = strtok_r(NULL, " \t\r\n", &sp);
                                if (!a1 || !a2 || a3) puts("Invalid syntax!");
                                else (void)ping_cmd(a1, a2);
                                h2 = 1;
                            }
                        }
                        if (!h2) {
                            char tmp[4096]; strncpy(tmp, execbuf, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                            char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                            if (t0 && strcmp(t0, "fg") == 0) {
                                char *a1 = strtok_r(NULL, " \t\r\n", &sp);
                                char *a2 = strtok_r(NULL, " \t\r\n", &sp);
                                if (a2) puts("Invalid syntax!");
                                else    (void)fg_cmd(a1);
                                h2 = 1;
                            }
                        }
                        if (!h2) {
                            char tmp[4096]; strncpy(tmp, execbuf, sizeof tmp - 1); tmp[sizeof tmp - 1] = '\0';
                            char *sp = NULL; char *t0 = strtok_r(tmp, " \t\r\n", &sp);
                            if (t0 && strcmp(t0, "bg") == 0) {
                                char *a1 = strtok_r(NULL, " \t\r\n", &sp);
                                char *a2 = strtok_r(NULL, " \t\r\n", &sp);
                                if (a2) puts("Invalid syntax!");
                                else    (void)bg_cmd(a1);
                                h2 = 1;
                            }
                        }
                        if (!h2) {
                            dexec_run_shell_cmd(execbuf);
                        }
                    }
                }
            }

            if (!handled) {
                dexec_run_shell_cmd(input);
            }

            if (should_log_original) {
                log_maybe_record(input);
            }
        }


        free(input);
    }
    return 0;
}
// ############## LLM Generated Code Ends ##############