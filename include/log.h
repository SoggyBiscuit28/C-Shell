#ifndef LOG_H
#define LOG_H

#include <stddef.h>

void log_init(const char *shell_home_abs);

void log_maybe_record(const char *shell_cmd);

int try_handle_log(const char *line, char *exec_buf, size_t exec_buf_sz);

#endif
