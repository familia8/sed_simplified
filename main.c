#define _POSIX_C_SOURCE 200809L
#include "operations.h"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char *make_temp_path(const char *path)
{
    const char name[] = ".sed-XXXXXX";
    const char *slash = strrchr(path, '/');
    size_t prefix = slash == NULL ? 0 : (size_t)(slash - path + 1);
    char *temp = malloc(prefix + sizeof(name));
    if (temp == NULL) {
        perror("Не удалось выделить память для пути");
        return NULL;
    }
    memcpy(temp, path, prefix);
    memcpy(temp + prefix, name, sizeof(name));
    return temp;
}

static void remove_temp(const char *path)
{
    if (unlink(path) != 0) {
        perror("Не удалось удалить временный файл");
    }
}

static FILE *open_temp(char *path)
{
    int fd = mkstemp(path);
    if (fd == -1) {
        perror("Не удалось создать временный файл");
        return NULL;
    }
    FILE *output = fdopen(fd, "w");
    if (output == NULL) {
        perror("Не удалось открыть поток временного файла");
        close(fd);
        remove_temp(path);
    }
    return output;
}

static int copy_permissions(FILE *input, FILE *output)
{
    struct stat info;
    if (fstat(fileno(input), &info) != 0 ||
        fchmod(fileno(output), info.st_mode & 0777) != 0) {
        perror("Не удалось сохранить права доступа");
        return 1;
    }
    return 0;
}

static int edit_file(const char *path, const Command *command)
{
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        perror(path);
        return 1;
    }
    char *temp = make_temp_path(path);
    FILE *output = temp == NULL ? NULL : open_temp(temp);
    if (output == NULL) {
        fclose(input);
        free(temp);
        return 1;
    }

    int status = process_lines(input, output, command);
    if (status == 0) {
        status = copy_permissions(input, output);
    }

    if (fclose(output) != 0) {
        perror("Ошибка закрытия временного файла после записи");
        status = 1;
    }
    if (fclose(input) != 0) {
        perror("Ошибка закрытия исходного файла");
        status = 1;
    }
    if (status == 0 && rename(temp, path) != 0) {
        perror("Не удалось заменить исходный файл");
        status = 1;
    }
    if (status != 0) {
        remove_temp(temp);
    }
    free(temp);
    return status;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Использование: %s файл 's/шаблон/замена/' или %s файл '/шаблон/d'\n",
                argv[0], argv[0]);
        return 1;
    }
    /* При лимите размера файла запись вернёт ошибку, и мы успеем удалить временный файл. */
    if (signal(SIGXFSZ, SIG_IGN) == SIG_ERR) {
        perror("Не удалось настроить обработку лимита размера файла");
        return 1;
    }
    Command command;
    if (parse_command(argv[2], &command) != 0) {
        return 1;
    }
    int status = edit_file(argv[1], &command);
    regfree(&command.regex);
    return status;
}
