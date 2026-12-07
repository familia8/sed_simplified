#ifndef COMMAND_H
#define COMMAND_H
#include <regex.h>

enum Operation { SUBSTITUTE, DELETE_LINE };

typedef struct {
    enum Operation operation;
    regex_t regex;
    const char *replacement;
} Command;

int parse_command(char *text, Command *command);
void print_regex_error(int code, const regex_t *regex);

#endif