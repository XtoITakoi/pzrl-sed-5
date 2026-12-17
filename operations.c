#define _POSIX_C_SOURCE 200809L

#include "operations.h"
#include <stdlib.h>
#include <string.h>

static int write_line(FILE *output, const char *line, const Command *command)
{
    if (command->action == 'p')
        return fprintf(output, "%s%s", command->text, line) >= 0;
    if (command->action == 's')
        return fprintf(output, "%s%s", line, command->text) >= 0;
    if (command->action == 'd')
        return fputs(line, output) != EOF;

    size_t length = strlen(command->text);
    const char *match;
    while ((match = strstr(line, command->text)) != NULL) {
        size_t prefix = (size_t)(match - line);
        if (fwrite(line, 1, prefix, output) != prefix ||
            fputs(command->replacement, output) == EOF)
            return 0;
        line = match + length;
    }
    return fputs(line, output) != EOF;
}

int process_lines(FILE *input, FILE *output, const Command *command)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int ok = 1;

    while ((length = getline(&line, &capacity, input)) >= 0) {
        if (memchr(line, '\0', (size_t)length)) {
            fprintf(stderr, "Входной файл содержит нулевой байт\n");
            ok = 0;
            break;
        }
        int newline = line[length - 1] == '\n';
        if (newline)
            line[length - 1] = '\0';
        if (command->action == 'd' && strstr(line, command->text))
            continue;

        if (!write_line(output, line, command) ||
            (newline && fputc('\n', output) == EOF)) {
            perror("Ошибка записи");
            ok = 0;
            break;
        }
    }
    if (ok && (ferror(input) || !feof(input))) {
        perror("Ошибка чтения");
        ok = 0;
    }
    free(line);
    return ok;
}
