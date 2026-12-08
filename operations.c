#define _POSIX_C_SOURCE 200809L
#include "operations.h"
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

static int write_bytes(FILE *output, const char *bytes, size_t count)
{
    if (fwrite(bytes, 1, count, output) != count || ferror(output)) {
        perror("Ошибка записи временного файла");
        return 1;
    }
    return 0;
}

static int replace_matches(FILE *output, const Command *command, const char *line)
{
    const char *cursor = line;
    size_t replacement_length = strlen(command->replacement);
    int after_nonempty = 0;

    for (;;) {
        regmatch_t match;
        int flags = cursor == line ? 0 : REG_NOTBOL;
        int code = regexec(&command->regex, cursor, 1, &match, flags);
        if (code == REG_NOMATCH) {
            return write_bytes(output, cursor, strlen(cursor));
        }
        if (code != 0) {
            print_regex_error(code, &command->regex);
            return 1;
        }

        if (write_bytes(output, cursor, (size_t)match.rm_so)) {
            return 1;
        }
        int empty = match.rm_so == match.rm_eo;
        if (!(empty && after_nonempty && match.rm_so == 0)) {
            if (write_bytes(output, command->replacement, replacement_length)) {
                return 1;
            }
        }
        cursor += match.rm_eo;
        after_nonempty = !empty;
        if (empty) {
            if (*cursor == '\0') {
                return 0;
            }
            if (write_bytes(output, cursor, 1)) {
                return 1;
            }
            cursor++;
        }
    }
}

static int process_line(FILE *output, const Command *command, char *line, size_t length)
{
    int has_newline = length > 0 && line[length - 1] == '\n';
    if (has_newline) {
        line[--length] = '\0';
    }
    if (memchr(line, '\0', length) != NULL) {
        fprintf(stderr, "В исходном файле встретился нулевой байт. Нужен текстовый файл.\n");
        return 1;
    }

    if (command->operation == DELETE_LINE) {
        int code = regexec(&command->regex, line, 0, NULL, 0);
        if (code == 0) {
            return 0;
        }
        if (code != REG_NOMATCH) {
            print_regex_error(code, &command->regex);
            return 1;
        }
        if (write_bytes(output, line, length)) {
            return 1;
        }
    } else if (replace_matches(output, command, line)) {
        return 1;
    }

    if (has_newline) {
        return write_bytes(output, "\n", 1);
    }
    return 0;
}

int process_lines(FILE *input, FILE *output, const Command *command)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int status = 0;

    while ((length = getline(&line, &capacity, input)) >= 0) {
        if (process_line(output, command, line, (size_t)length)) {
            status = 1;
            break;
        }
    }
    if (status == 0 && (ferror(input) || !feof(input))) {
        perror("Ошибка чтения исходного файла");
        status = 1;
    }
    free(line);
    return status;
}
