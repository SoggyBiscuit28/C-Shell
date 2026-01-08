#ifndef INPUT_PARSING_H
#define INPUT_PARSING_H

int ip_is_blank(const char *s);

int ip_validate_shell_cmd(const char *s);

int check_syntax(const char *s);

#endif
