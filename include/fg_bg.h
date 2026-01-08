#ifndef FG_BG_H
#define FG_BG_H

#include <sys/types.h>

#define JOB_CMD_MAX 1024
#define JOBS_MAX    128

typedef enum {
    JOB_RUNNING = 0,
    JOB_STOPPED = 1
} job_state_t;

typedef struct {
    int   in_use;
    int   job_id;
    pid_t pgid;
    pid_t repr_pid;
    job_state_t state;
    char  cmd[JOB_CMD_MAX];
} job_t;

void jobs_init(void);

int  jobs_add(pid_t pgid, pid_t repr_pid, const char *cmd, job_state_t st);

int  jobs_add_stopped_from_fg(pid_t pgid, const char *cmd);

void jobs_mark_running(pid_t pgid);
void jobs_mark_stopped(pid_t pgid);

void jobs_remove_by_pgid(pid_t pgid);

void jobs_poll(void);

job_t *jobs_get_by_number(int jobno);
job_t *jobs_get_mru(void);

void jobs_print_sorted_by_cmd(void);

void jobs_kill_all(int sig);

int  fg_cmd(const char *jobno_opt);
int  bg_cmd(const char *jobno_opt);

#endif
