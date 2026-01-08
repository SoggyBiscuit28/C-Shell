#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "activities.h"
#include "fg_bg.h"

#include <stdio.h>

void activities_cmd(void) {
    jobs_poll();
    jobs_print_sorted_by_cmd();
}
