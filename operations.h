#ifndef OPERATIONS_H
#define OPERATIONS_H
#include <stdio.h>
#include "command.h"

/* обрабатывает все строки, сохраняя потоки открытыми. 0 — успех 1 — ошибка */
int process_lines(FILE *input, FILE *output, const Command *command);

#endif
