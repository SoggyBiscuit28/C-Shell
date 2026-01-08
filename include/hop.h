#ifndef HOP_H
#define HOP_H

#include <stddef.h>

void hop_init(void);

int try_handle_hop(const char *line);

int hop_prev_is_set(void);

int hop_get_prev(char *buf, size_t bufn);

#endif
