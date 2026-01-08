#ifndef C_EXEC_H
#define C_EXEC_H

#include <sys/types.h>
#include <stddef.h>

void cexec_init(void);

int cexec_run_first_cmd_group_from_line(const char *line);

int cexec_run_cmd_group(const char *cmd_group, int background, pid_t *out_pid);

extern int reveal_run_argv(int argc, char **argv);
extern int try_handle_log(const char *line, char *exec_buf, size_t exec_buf_sz);

#endif
