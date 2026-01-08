#ifndef CTRL_H
#define CTRL_H

#include <sys/types.h>

void ctrl_init(void);
void ctrl_set_foreground_pgid(pid_t pgid);
void ctrl_clear_foreground_pgid(void);
pid_t ctrl_get_foreground_pgid(void);

__attribute__((noreturn)) void ctrl_handle_eof_and_exit(void);

#endif
