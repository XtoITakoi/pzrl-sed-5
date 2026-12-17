#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <stdio.h>

typedef struct {
    char action;
    const char *text;
    const char *replacement;
} Command;

int process_lines(FILE *input, FILE *output, const Command *command);

#endif
