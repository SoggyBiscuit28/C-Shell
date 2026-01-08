CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm -I./include

SRCS = src/shell.c src/prompt.c src/input_parsing.c src/hop.c src/reveal.c src/log.c src/c_exec.c src/d_exec.c src/activities.c src/ping.c src/ctrl.c src/fg_bg.c

OBJS = $(SRCS:.c=.o)

all: shell.out

clean:
	rm -f shell.out .osn_shell_log src/*.o

shell.out: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
