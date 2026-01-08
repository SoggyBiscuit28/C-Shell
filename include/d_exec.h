#ifndef D_EXEC_H
#define D_EXEC_H

#include <sys/types.h>

void dexec_init(void);

void dexec_poll_bg(void);

int dexec_run_shell_cmd(const char *line);

#endif
