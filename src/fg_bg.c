// ############## LLM Generated Code Begins ##############
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "fg_bg.h"
#include "ctrl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

static job_t g_jobs[JOBS_MAX];
static int   g_next_job_id = 1;

static job_t *alloc_slot(void) {
    for (int i = 0; i < JOBS_MAX; i++) {
        if (!g_jobs[i].in_use) {
            memset(&g_jobs[i], 0, sizeof(g_jobs[i]));
            g_jobs[i].in_use = 1;
            g_jobs[i].job_id = g_next_job_id++;
            return &g_jobs[i];
        }
    }
    return NULL;
}

static job_t *find_by_pgid(pid_t pgid) {
    for (int i = 0; i < JOBS_MAX; i++)
        if (g_jobs[i].in_use && g_jobs[i].pgid == pgid)
            return &g_jobs[i];
    return NULL;
}

job_t *jobs_get_by_number(int jobno) {
    for (int i = 0; i < JOBS_MAX; i++)
        if (g_jobs[i].in_use && g_jobs[i].job_id == jobno)
            return &g_jobs[i];
    return NULL;
}

job_t *jobs_get_mru(void) {
    job_t *best = NULL;
    for (int i = 0; i < JOBS_MAX; i++) {
        if (g_jobs[i].in_use) {
            if (!best || g_jobs[i].job_id > best->job_id)
                best = &g_jobs[i];
        }
    }
    return best;
}

void jobs_init(void) {
    memset(g_jobs, 0, sizeof(g_jobs));
    g_next_job_id = 1;
}

int jobs_add(pid_t pgid, pid_t repr_pid, const char *cmd, job_state_t st) {
    job_t *j = alloc_slot();
    if (!j) return -1;
    j->pgid = pgid;
    j->repr_pid = repr_pid > 0 ? repr_pid : pgid;
    j->state = st;
    if (cmd && *cmd) {
        strncpy(j->cmd, cmd, JOB_CMD_MAX - 1);
        j->cmd[JOB_CMD_MAX - 1] = '\0';
    } else {
        snprintf(j->cmd, JOB_CMD_MAX, "<unknown>");
    }
    return j->job_id;
}

int jobs_add_stopped_from_fg(pid_t pgid, const char *cmd) {
    job_t *existing = find_by_pgid(pgid);
    if (existing) {
        existing->state = JOB_STOPPED;
        printf("[%d] Stopped %s\n", existing->job_id, existing->cmd[0] ? existing->cmd : "<unknown>");
        return existing->job_id;
    }
    int id = jobs_add(pgid, pgid, cmd, JOB_STOPPED);
    job_t *j = jobs_get_by_number(id);
    if (j) {
        printf("[%d] Stopped %s\n", j->job_id, j->cmd);
    }
    return id;
}

void jobs_mark_running(pid_t pgid) {
    job_t *j = find_by_pgid(pgid);
    if (j) j->state = JOB_RUNNING;
}

void jobs_mark_stopped(pid_t pgid) {
    job_t *j = find_by_pgid(pgid);
    if (j) j->state = JOB_STOPPED;
}

void jobs_remove_by_pgid(pid_t pgid) {
    job_t *j = find_by_pgid(pgid);
    if (j) memset(j, 0, sizeof(*j));
}

static int group_has_children(pid_t pgid) {
    int status;
    pid_t r = waitpid(-pgid, &status, WNOHANG | WUNTRACED | WCONTINUED);
    if (r > 0) {
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
        //previous child may still exist
        } else if (WIFSTOPPED(status)) {
            jobs_mark_stopped(pgid);
        } else if (WIFCONTINUED(status)) {
            jobs_mark_running(pgid);
        }
        return 1;
    }
    if (r == 0) return 1;
    if (errno == ECHILD) return 0;
    return 1;
}

void jobs_poll(void) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        pid_t pg = getpgid(pid);
        if (pg < 0) continue;
        job_t *j = find_by_pgid(pg);
        if (!j) continue;

        if (WIFEXITED(status)) {
            if (!group_has_children(pg)) {
                jobs_remove_by_pgid(pg);
            }
        } else if (WIFSIGNALED(status)) {
            if (!group_has_children(pg)) {
                jobs_remove_by_pgid(pg);
            }
        } else if (WIFSTOPPED(status)) {
            jobs_mark_stopped(pg);
        } else if (WIFCONTINUED(status)) {
            jobs_mark_running(pg);
        }
    }
}

static int cmp_jobs_by_cmd(const void *a, const void *b) {
    const job_t * const *ja = (const job_t * const *)a;
    const job_t * const *jb = (const job_t * const *)b;
    return strcmp((*ja)->cmd, (*jb)->cmd); //ASCII sorting
}

void jobs_print_sorted_by_cmd(void) {
    job_t *ptrs[JOBS_MAX];
    int n = 0;

    for (int i = 0; i < JOBS_MAX; i++) {
        if (g_jobs[i].in_use) {
            if (!group_has_children(g_jobs[i].pgid)) {
                memset(&g_jobs[i], 0, sizeof(g_jobs[i]));
            }
        }
    }

    for (int i = 0; i < JOBS_MAX; i++) {
        if (g_jobs[i].in_use) {
            ptrs[n++] = &g_jobs[i];
        }
    }

    qsort(ptrs, n, sizeof(ptrs[0]), cmp_jobs_by_cmd);

    for (int i = 0; i < n; i++) {
        const char *state = (ptrs[i]->state == JOB_RUNNING) ? "Running" : "Stopped";
        printf("[%d] : %s - %s\n", (int)ptrs[i]->pgid, ptrs[i]->cmd, state);
    }
}

void jobs_kill_all(int sig) {
    for (int i = 0; i < JOBS_MAX; i++) {
        if (g_jobs[i].in_use) {
            kill(-g_jobs[i].pgid, sig); // superkill spree for jobs
        }
    }
}

/* ========= E.4: fg/bg commands ========= */

static job_t *resolve_job_arg_or_mru(const char *arg) {
    if (!arg || !*arg) {
        return jobs_get_mru();
    }
    char *e = NULL;
    long v = strtol(arg, &e, 10);
    if (!arg || *arg == '\0' || e == arg || *e != '\0') {
        return NULL;
    }
    return jobs_get_by_number((int)v);
}

int fg_cmd(const char *jobno_opt) {
    job_t *j = resolve_job_arg_or_mru(jobno_opt);
    if (!j) { puts("No such job"); return -1; }

    printf("%s\n", j->cmd);

    ctrl_set_foreground_pgid(j->pgid);
    if (j->state == JOB_STOPPED) {
        kill(-j->pgid, SIGCONT);
        j->state = JOB_RUNNING;
    }

    int status;
    pid_t r;
    for (;;) {
        r = waitpid(-j->pgid, &status, WUNTRACED);
        if (r == -1) {
            if (errno == ECHILD) {
                jobs_remove_by_pgid(j->pgid);
                break;
            }
            continue;
        }
        if (WIFSTOPPED(status)) {
            jobs_add_stopped_from_fg(j->pgid, j->cmd);
            break;
        }
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            if (!group_has_children(j->pgid)) {
                jobs_remove_by_pgid(j->pgid);
                break;
            }
        }
    }

    ctrl_clear_foreground_pgid();
    return 0;
}

int bg_cmd(const char *jobno_opt) {
    job_t *j = resolve_job_arg_or_mru(jobno_opt);
    if (!j) { puts("No such job"); return -1; }
    if (j->state == JOB_RUNNING) {
        puts("Job already running");
        return -1;
    }

    if (kill(-j->pgid, SIGCONT) == -1) {
        puts("No such job");
        return -1;
    }
    j->state = JOB_RUNNING;
    printf("[%d] %s &\n", j->job_id, j->cmd);
    return 0;
}
// ############## LLM Generated Code Ends ##############