#include "command.h"
#include <stdio.h>
#include <string.h>

void print_regex_error(int code, const regex_t *regex)
{
    char message[256];
    regerror(code, regex, message, sizeof(message));
    fprintf(stderr, "Ошибка регулярного выражения: %s\n", message);
}

int parse_command(char *text, Command *command)
{
    char *pattern;
    if (strncmp(text, "s/", 2) == 0) {
        command->operation = SUBSTITUTE;
        pattern = text + 2;
    } else if (text[0] == '/') {
        command->operation = DELETE_LINE;
        pattern = text + 1;
    } else {
        fprintf(stderr, "Ожидается команда s/шаблон/замена/ или /шаблон/d.\n");
        return 1;
    }

    char *separator = strchr(pattern, '/');
    if (separator == NULL) {
        fprintf(stderr, "После шаблона нужен разделитель '/'.\n");
        return 1;
    }
    if (separator == pattern) {
        fprintf(stderr, "Пустой шаблон поиска.\n");
        return 1;
    }

    *separator = '\0';
    char *tail = separator + 1;
    if (command->operation == SUBSTITUTE) {
        char *end = strchr(tail, '/');
        if (end == NULL || end[1] != '\0') {
            fprintf(stderr, "Замена должна заканчиваться одним '/' без флагов.\n");
            return 1;
        }
        *end = '\0';
        command->replacement = tail;
    } else {
        if (strcmp(tail, "d") != 0) {
            fprintf(stderr, "После /шаблон/ ожидается только буква d.\n");
            return 1;
        }
        command->replacement = NULL;
    }

    int code = regcomp(&command->regex, pattern, REG_EXTENDED);
    if (code != 0) {
        print_regex_error(code, &command->regex);
        return 1;
    }
    return 0;
}
