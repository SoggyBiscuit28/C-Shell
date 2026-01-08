// ############## LLM Generated Code Begins ##############
#include "c_exec.h"
#include "ctrl.h"
#include "fg_bg.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>
#include <termios.h>
#include <ctype.h>

extern int dexec_run_shell_cmd(const char *line);

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static pid_t g_join_pgid = 0;

static void skws(const char **pp) {
    const unsigned char *p = (const unsigned char*)*pp;
    while (*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    *pp = (const char*)p;
}
static int isspec(int c) { return c=='|'||c=='&'||c=='>'||c=='<'||c==';'||c=='\0'; }

static char *dup_slice(const char *s, size_t n) {
    char *r = (char*)malloc(n+1);
    if (!r) return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

typedef struct {
    int   kind;
    char *path;
} Redir;

typedef struct {
    char  **argv;
    int     argc;
    char   *in_file;
    char   *out_file;
    int     out_append;
    Redir  *redirs;
    int     nredirs;
} Cmd;

typedef struct {
    Cmd  *cmds;
    int   ncmd;
} Pipeline;

static void free_cmd(Cmd *c){
    if (!c) return;
    for (int i=0;i<c->argc;i++) free(c->argv[i]);
    free(c->argv);

    if (c->redirs) {
        for (int i=0;i<c->nredirs;i++) free(c->redirs[i].path);
        free(c->redirs);
    }
    memset(c,0,sizeof(*c));
}
static void free_pipeline(Pipeline *pl){
    if (!pl) return;
    for (int i=0;i<pl->ncmd;i++) free_cmd(&pl->cmds[i]);
    free(pl->cmds);
    memset(pl,0,sizeof(*pl));
}

static int parse_name(const char **pp, char **out){
    const char *p=*pp; skws(&p);
    const char *st=p;
    while (*p && !isspace((unsigned char)*p) && !isspec((unsigned char)*p)) ++p;
    if (p==st) return 0;
    *out = dup_slice(st,(size_t)(p-st));
    if (!*out) return -1;
    *pp = p;
    return 1;
}

static int parse_redir_in(const char **pp, char **fname){
    const char *p=*pp; skws(&p);
    if (*p!='<') return 0;
    ++p; skws(&p);
    char *nm=NULL; int r=parse_name(&p,&nm); if (r<=0){ free(nm); return (r<0?-1:0); }
    *fname=nm; *pp=p; return 1;
}
static int parse_redir_out(const char **pp, char **fname, int *append){
    const char *p=*pp; skws(&p);
    if (*p!='>') return 0;
    ++p; *append=0;
    if (*p=='>'){ *append=1; ++p; }
    skws(&p);
    char *nm=NULL; int r=parse_name(&p,&nm); if (r<=0){ free(nm); return (r<0?-1:0); }
    *fname=nm; *pp=p; return 1;
}

static int push_redir(Cmd *c, int kind, char *path){
    Redir *nv = (Redir*)realloc(c->redirs, sizeof(Redir)*(c->nredirs+1));
    if (!nv){ free(path); return -1; }
    c->redirs = nv;
    c->redirs[c->nredirs].kind = kind;
    c->redirs[c->nredirs].path = path;
    c->nredirs++;
    return 1;
}

static int parse_atomic(const char **pp, Cmd *out){
    memset(out,0,sizeof(*out));
    const char *p=*pp;

    char *nm=NULL; int r=parse_name(&p,&nm);
    if (r<=0){ free(nm); return (r<0?-1:0); }
    out->argv=(char**)malloc(sizeof(char*)*2);
    if (!out->argv){ free(nm); return -1; }
    out->argv[0]=nm; out->argv[1]=NULL; out->argc=1;

    for(;;){
        const char *save=p; skws(&p);
        char *f=NULL; int app=0;

        r=parse_redir_in(&p,&f);
        if (r<0){ return -1; }
        if (r>0){
            if (push_redir(out, 0, f) < 0) return -1;
            out->in_file=f;
            continue;
        }

        r=parse_redir_out(&p,&f,&app);
        if (r<0){ return -1; }
        if (r>0){
            if (push_redir(out, app?2:1, f) < 0) return -1;
            out->out_file=f; out->out_append=app;
            continue;
        }

        char *arg=NULL; r=parse_name(&p,&arg);
        if (r<0){ return -1; }
        if (r>0){
            char **nv = (char**)realloc(out->argv, sizeof(char*)*(out->argc+2));
            if (!nv){ free(arg); return -1; }
            out->argv=nv; out->argv[out->argc++]=arg; out->argv[out->argc]=NULL;
            continue;
        }
        p=save; break;
    }
    *pp=p; return 1;
}

static int parse_cmd_group(const char *s, size_t n, Pipeline *pl){
    memset(pl,0,sizeof(*pl));
    const char *p=s, *end=s+n;

    pl->cmds=(Cmd*)calloc(1,sizeof(Cmd));
    if (!pl->cmds) return -1;
    pl->ncmd=0;

    for(;;){
        Cmd c; int r=parse_atomic(&p,&c);
        if (r<=0){ free_pipeline(pl); return (r<0?-1:0); }
        Cmd *nv = (Cmd*)realloc(pl->cmds, sizeof(Cmd)*(pl->ncmd+1));
        if (!nv){ free_cmd(&c); free_pipeline(pl); return -1; }
        pl->cmds=nv; pl->cmds[pl->ncmd++]=c;

        const char *save=p; skws(&p);
        if (p>=end) break;
        if (*p=='|'){ ++p; continue; }
        p=save; break;
    }
    return 1;
}

// ====================== Launching (exec/dup/pipe) =======================

static int open_for_read(const char *path, int *fd_out){
    int fd = open(path, O_RDONLY);
    if (fd<0){
        puts("No such file or directory");
        return 0;
    }
    *fd_out=fd; return 1;
}
static int open_for_write(const char *path, int append, int *fd_out){
    int flags = O_WRONLY | O_CREAT | (append? O_APPEND : O_TRUNC);
    int fd = open(path, flags, 0644);
    if (fd<0){
        puts("Unable to create file for writing");
        return 0;
    }
    *fd_out=fd; return 1;
}

static void exec_or_die(char *const argv[]){
    execvp(argv[0], argv);
    puts("Command not found!");
    _exit(127);
}

static void give_tty_to(pid_t pg) {
    if (!isatty(STDIN_FILENO)) return;
    struct sigaction oldact, ign;
    memset(&ign, 0, sizeof ign);
    ign.sa_handler = SIG_IGN;
    sigaction(SIGTTOU, &ign, &oldact);
    (void)tcsetpgrp(STDIN_FILENO, pg);
    sigaction(SIGTTOU, &oldact, NULL);
}

static int launch_pipeline_fg(Pipeline *pl){
    int n=pl->ncmd;
    int (*pipes)[2] = NULL;
    if (n>1){
        pipes = (int (*)[2])malloc(sizeof(int[2])*(n-1));
        if (!pipes) return -1;
        for(int i=0;i<n-1;i++) if (pipe(pipes[i])<0){ free(pipes); return -1; }
    }

    pid_t *pids = (pid_t*)malloc(sizeof(pid_t)*n);
    if (!pids){
        if(pipes) free(pipes);
        return -1;
    }

    pid_t pipeline_pgid = -1;
    for (int i = 0; i < n; i++) {
        int in_fd  = -1;
        int out_fd = -1;
        int had_in_redir = 0, had_out_redir = 0;
        int redir_error = 0;

        for (int rdx = 0; rdx < pl->cmds[i].nredirs; ++rdx) {
            Redir *rd = &pl->cmds[i].redirs[rdx];

            if (rd->kind == 0) {
                int tfd;
                if (!open_for_read(rd->path, &tfd)) {
                    // if (i > 0)      close(pipes[i-1][0]);
                    // if (i < n - 1)  close(pipes[i][1]);
                    pids[i] = -1;
                    redir_error = 1;
                    break;
                }
                had_in_redir = 1;
                if (in_fd >= 0) close(in_fd);
                in_fd = tfd;

            } else {
                int tfd;
                if (!open_for_write(rd->path, rd->kind==2, &tfd)) {
                    // if (i > 0)      close(pipes[i-1][0]);
                    // if (i < n - 1)  close(pipes[i][1]);
                    pids[i] = -1;
                    redir_error = 1;
                    break;
                }
                had_out_redir = 1;
                if (out_fd >= 0) close(out_fd);
                out_fd = tfd;
            }
        }
        if (redir_error) continue;

        /* Default to pipes if no explicit redirection */
        if (!had_in_redir  && i > 0)     in_fd  = pipes[i-1][0];
        if (!had_out_redir && i < n - 1) out_fd = pipes[i][1];

        pid_t pid = fork();
        if (pid < 0) {
            if (in_fd  >= 0 && in_fd  != STDIN_FILENO)  close(in_fd);
            if (out_fd >= 0 && out_fd != STDOUT_FILENO) close(out_fd);
            pids[i] = -1;
            continue;
        }

        if (pid == 0) {
            if (g_join_pgid > 0) {
                setpgid(0, g_join_pgid);
            } else {
                if (pipeline_pgid == -1) setpgid(0, 0);
                else                     setpgid(0, pipeline_pgid);
            }

            if (n > 1) {
                for (int k = 0; k < n - 1; k++) {
                    if (pipes[k][0] != in_fd)  close(pipes[k][0]);
                    if (pipes[k][1] != out_fd) close(pipes[k][1]);
                }
            }
            if (in_fd  >= 0 && in_fd  != STDIN_FILENO)  dup2(in_fd,  STDIN_FILENO);
            if (out_fd >= 0 && out_fd != STDOUT_FILENO) dup2(out_fd, STDOUT_FILENO);

            if (in_fd  > STDIN_FILENO)  close(in_fd);
            if (out_fd > STDOUT_FILENO) close(out_fd);
            if (pl->cmds[i].argv && pl->cmds[i].argv[0]) {
                char *bn = pl->cmds[i].argv[0];

                if (strcmp(bn, "reveal") == 0) {
                    (void)reveal_run_argv(pl->cmds[i].argc, pl->cmds[i].argv);
                    _exit(0);
                }

                if (strcmp(bn, "log") == 0) {
                    int argc = pl->cmds[i].argc;
                    char **argv = pl->cmds[i].argv;

                    if (argc == 1) {
                        (void)try_handle_log("log", NULL, 0);
                        _exit(0);
                    }
                    if (argc == 2 && strcmp(argv[1], "purge") == 0) {
                        (void)try_handle_log("log purge", NULL, 0);
                        _exit(0);
                    }
                    if (argc == 3 && strcmp(argv[1], "execute") == 0) {
                        char mini[128], execbuf[4096];
                        snprintf(mini, sizeof mini, "log execute %s", argv[2]);
                        int lr = try_handle_log(mini, execbuf, sizeof execbuf);
                        if (lr == 2) {
                            (void)dexec_run_shell_cmd(execbuf);
                            _exit(0);
                        }
                        puts("Invalid Syntax!");
                        _exit(0);
                    }

                    puts("Invalid Syntax!");
                    _exit(0);
                }
            }
            
            exec_or_die(pl->cmds[i].argv);
        }

        pids[i] = pid;
        if (g_join_pgid > 0) {
            setpgid(pid, g_join_pgid);
        } else {
            if (pipeline_pgid == -1) {
                pipeline_pgid = pid;
                setpgid(pid, pipeline_pgid);
                ctrl_set_foreground_pgid(pipeline_pgid);
            } else {
                setpgid(pid, pipeline_pgid);
            }
        }

        // if (i > 0)      close(pipes[i-1][0]);
        // if (i < n - 1)  close(pipes[i][1]);

        if (had_in_redir  && in_fd  >= 0) close(in_fd);
        if (had_out_redir && out_fd >= 0) close(out_fd);
    }

    if (n > 1 && pipes) {
        for (int k = 0; k < n - 1; k++) {
            close(pipes[k][0]);
            close(pipes[k][1]);
        }
    }

    /* ----- Foreground wait with stop handling (Ctrl-Z) ----- */
    if (g_join_pgid == 0  && pipeline_pgid > 0) {
        /* Give the terminal to the foreground pipeline so ^C/^Z/^D go there. */
        give_tty_to(pipeline_pgid);
        int status;
        for (;;) {
            pid_t r = waitpid(-pipeline_pgid, &status, WUNTRACED);
            if (r == -1) {
                if (errno == ECHILD) break;
                continue;
            }
            if (WIFSTOPPED(status)) {
                give_tty_to(getpgrp());
                jobs_add_stopped_from_fg(pipeline_pgid, pl->cmds[0].argv[0]);
                break;
            }
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                continue;
            }
        }
        give_tty_to(getpgrp());
        ctrl_clear_foreground_pgid();
    } else {
        for (int i=0;i<n;i++){
            if (pids[i]>0){
                int st; (void)waitpid(pids[i], &st, 0);
            }
        }
    }

    free(pids);
    if (pipes) free(pipes);
    return 1;
}

static int launch_pipeline_bg(Pipeline *pl, pid_t *out_pid){
    pid_t wrap = fork();
    if (wrap<0) return -1;
    if (wrap==0){
        setpgid(0, 0);
        g_join_pgid = getpgrp();

        int need_null = 1;
        for (int i=0;i<pl->ncmd;i++){
            if (pl->cmds[i].in_file){ need_null=0; break; }
        }
        if (need_null){
            int nullfd = open("/dev/null", O_RDONLY);
            if (nullfd>=0){ dup2(nullfd, STDIN_FILENO); if (nullfd>STDIN_FILENO) close(nullfd); }
        }
        (void)launch_pipeline_fg(pl);
        g_join_pgid = 0;
        _exit(0);
    }
    if (out_pid) *out_pid = wrap;
    return 1;
}

void cexec_init(void){ }

int cexec_run_cmd_group(const char *cmd_group, int background, pid_t *out_pid){
    if (!cmd_group) return 0;
    const char *p=cmd_group; skws(&p);
    size_t len = strlen(p);
    while (len && (p[len-1]==' '||p[len-1]=='\t'||p[len-1]=='\n'||p[len-1]=='\r')) --len;
    if (len==0) return 0;

    Pipeline pl; int pr = parse_cmd_group(p, len, &pl);
    if (pr<=0) return -1;

    int r = 1;
    if (!background) r = launch_pipeline_fg(&pl);
    else             r = launch_pipeline_bg(&pl, out_pid);

    free_pipeline(&pl);
    return (r<=0 ? -1 : 1);
}

int cexec_run_first_cmd_group_from_line(const char *line){
    if (!line) return 0;
    const char *p=line; skws(&p);
    if (!*p) return 0;
    const char *start=p;
    for (; *p; ++p){
        if (*p==';' || *p=='&') break;
    }
    size_t n = (size_t)(p-start);
    char *slice = dup_slice(start, n);
    if (!slice) return -1;
    int r = cexec_run_cmd_group(slice, 0, NULL);
    free(slice);
    return r;
}
// ############## LLM Generated Code ends ##############