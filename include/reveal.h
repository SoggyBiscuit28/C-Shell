#ifndef REVEAL_H
#define REVEAL_H

#include <stddef.h>

void reveal_init(const char *shell_home_abs);

int try_handle_reveal(const char *line);

#endif
