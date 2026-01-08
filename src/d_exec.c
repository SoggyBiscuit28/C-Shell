// ############## LLM Generated Code Begins ##############
#include "d_exec.h"
#include "c_exec.h"
#include "fg_bg.h"
#include "hop.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    pid_t pid;
    char  name[256];
    int   jobno;
    int   alive;
} Job;

static Job  *g_jobs = NULL;
static int   g_jobs_n = 0;
static int   g_jobs_cap = 0;
static int   g_next_jobno = 1;

static void jobs_clear(void){
    free(g_jobs); g_jobs=NULL; g_jobs_n=g_jobs_cap=0; g_next_jobno=1;
}
void dexec_init(void){ jobs_clear(); }

static const char* first_token(const char *s, char buf[], size_t bufsz){
    buf[0] = '\0';
    if (!s) return NULL;
    while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') s++;
    if (!*s) return NULL;
    size_t i=0;
    while (s[i] && !isspace((unsigned char)s[i]) &&
           s[i] != '|' && s[i] != '<' && s[i] != '>' && s[i] != ';' && s[i] != '&') {
        if (i+1 < bufsz) buf[i] = s[i];
        i++;
    }
    if (bufsz) buf[i < bufsz ? i : bufsz-1] = '\0';
    return s;
}

static void skws(const char **pp){
    const unsigned char *p=(const unsigned char*)(*pp);
    while (*p==' '||*p=='\t'||*p=='\n'||*p=='\r') ++p;
    *pp=(const char*)p;
}

static void first_cmd_name(const char *s, char out[256]){
    out[0]='\0';
    const char *p=s; skws(&p);
    const char *st=p;
    while (*p && !isspace((unsigned char)*p) && *p!='|' && *p!='<' && *p!='>' && *p!=';' && *p!='&') ++p;
    size_t n=(size_t)(p-st); if (n>=255) n=255;
    memcpy(out, st, n); out[n]='\0';
}

static void dexec_jobs_add(pid_t pid, const char *cmd_group){
    if (g_jobs_n==g_jobs_cap){
        int ncap = g_jobs_cap? g_jobs_cap*2 : 16;
        Job *nv=(Job*)realloc(g_jobs, sizeof(Job)*ncap);
        if (!nv) return;
        g_jobs=nv; g_jobs_cap=ncap;
    }
    Job *j=&g_jobs[g_jobs_n++];
    j->pid=pid; j->alive=1; j->jobno=g_next_jobno++;
    first_cmd_name(cmd_group, j->name);
    if (j->name[0]=='\0') snprintf(j->name,sizeof j->name,"(child)");
    printf("[%d] %d\n", j->jobno, (int)j->pid);
}

void dexec_poll_bg(void){
    int status; pid_t pid;
    for(;;){
        pid = waitpid(-1, &status, WNOHANG);
        if (pid<=0) break;
        for (int i=0;i<g_jobs_n;i++){
            if (g_jobs[i].alive && g_jobs[i].pid==pid){
                g_jobs[i].alive=0;
                int normal = (WIFEXITED(status) && WEXITSTATUS(status)==0);
                if (normal)
                    printf("%s with pid %d exited normally\n", g_jobs[i].name, (int)pid);
                else
                    printf("%s with pid %d exited abnormally\n", g_jobs[i].name, (int)pid);
                break;
            }
        }
    }
}

static const char* slice_one_group(const char *p, char **group_out, char *sep_out, int *has_trailing_amp){
    skws(&p);
    if (!*p){ *group_out=NULL; *sep_out=0; *has_trailing_amp=0; return p; }
    const char *start=p;
    *has_trailing_amp=0;
    for(;;){
        if (!*p) break;
        if (*p=='|' ){
            ++p; continue;
        }
        if (*p==';' || *p=='&'){
            size_t n=(size_t)(p-start);
            *group_out=(char*)malloc(n+1);
            if (!*group_out) { *sep_out=0; return p; }
            memcpy(*group_out,start,n); (*group_out)[n]='\0';
            *sep_out=*p; ++p;
            return p;
        }
        ++p;
    }
    {
        size_t n_total = (size_t)(p-start);
        const char *q=start; size_t ntrim=n_total;
        while (ntrim && (q[ntrim-1]==' '||q[ntrim-1]=='\t'||q[ntrim-1]=='\n'||q[ntrim-1]=='\r')) --ntrim;
        if (ntrim>0 && q[ntrim-1]=='&'){
            *has_trailing_amp=1;
            size_t m=ntrim-1;
            while (m && (q[m-1]==' '||q[m-1]=='\t'||q[m-1]=='\n'||q[m-1]=='\r')) --m;
            *group_out = (char*)malloc(m+1);
            if (!*group_out){ *sep_out=0; return p; }
            memcpy(*group_out,q,m); (*group_out)[m]='\0';
            *sep_out=0;
            return p;
        }
    }
    *group_out=(char*)malloc((size_t)(p-start)+1);
    if (!*group_out){ *sep_out=0; return p; }
    memcpy(*group_out,start,(size_t)(p-start)); (*group_out)[(size_t)(p-start)]='\0';
    *sep_out=0;
    return p;
}

int dexec_run_shell_cmd(const char *line){
    if (!line) return 0;

    const char *p=line;
    int did_any=0;

    for(;;){
        char *group=NULL; char sep=0; int has_trailing_amp=0;
        p = slice_one_group(p, &group, &sep, &has_trailing_amp);
        if (!group){ break; }
        int background = (sep=='&') || (sep==0 && has_trailing_amp);

        {
            char tok[256];
            first_token(group, tok, sizeof tok);
            if (tok[0] && strcmp(tok, "hop") == 0) {
                (void)try_handle_hop(group);

                free(group);
                did_any = 1;

                if (!sep) break;
                continue;
            }
        }


        if (background){
            pid_t bgpid=0;
            (void)cexec_run_cmd_group(group, 1, &bgpid);
            dexec_jobs_add(bgpid, group);
            (void)jobs_add(bgpid, bgpid, group, JOB_RUNNING);

        } else {
            (void)cexec_run_cmd_group(group, 0, NULL);
        }

        free(group);
        did_any=1;

        if (!sep) break;
    }

    return did_any?1:0;
}
// ############## LLM Generated Code Begins ##############
