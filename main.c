#define _XOPEN_SOURCE 700

#include "operations.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static FILE *open_input(const char *path, struct stat *info)
{
    int fd = open(path, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        perror(path);
        return NULL;
    }

    FILE *input = NULL;
    if (fstat(fd, info) != 0)
        perror("Ошибка проверки файла");
    else if (!S_ISREG(info->st_mode))
        fprintf(stderr, "%s: нужен обычный файл\n", path);
    else if ((input = fdopen(fd, "r")) == NULL)
        perror("Ошибка открытия файла");

    if (input == NULL)
        close(fd);
    return input;
}

static int edit_file(const char *path, const Command *command)
{
    struct stat info;
    FILE *input = open_input(path, &info);
    if (input == NULL)
        return 0;

    const char suffix[] = ".sed_simplified.XXXXXX";
    size_t directory = (size_t)(strrchr(path, '/') - path) + 1;
    char *temporary = malloc(directory + sizeof suffix);
    if (temporary == NULL) {
        perror("Ошибка выделения памяти");
        fclose(input);
        return 0;
    }
    memcpy(temporary, path, directory);
    memcpy(temporary + directory, suffix, sizeof suffix);

    int ok = 0;
    int fd = mkstemp(temporary);
    if (fd < 0) {
        perror("Ошибка создания временного файла");
        fclose(input);
    } else {
        FILE *output = fdopen(fd, "w");
        if (output == NULL) {
            perror("Ошибка открытия временного файла");
            close(fd);
        } else {
            ok = process_lines(input, output, command);
            if (ok && fflush(output) == EOF) {
                perror("Ошибка записи");
                ok = 0;
            }
            if (ok && fchmod(fd, info.st_mode & 0777) != 0) {
                perror("Ошибка сохранения прав файла");
                ok = 0;
            }
            if (fclose(output) == EOF && ok) {
                perror("Ошибка записи");
                ok = 0;
            }
        }
        if (fclose(input) == EOF && ok) {
            perror("Ошибка закрытия исходного файла");
            ok = 0;
        }
        if (ok && rename(temporary, path) != 0) {
            perror("Ошибка замены файла");
            ok = 0;
        }
        if (!ok)
            unlink(temporary);
    }

    free(temporary);
    return ok;
}


int main(int argc, char **argv)
{
    if (argc < 4 || argv[2][0] != '-' || !argv[2][1] || argv[2][2] ||
        !strchr("rdps", argv[2][1]) || argc != (argv[2][1] == 'r' ? 5 : 4)) {
        fprintf(stderr, "Использование: %s файл -r поиск замена | -d текст | -p начало | -s конец\n", argv[0]);
        return 1;
    }

    Command command = {argv[2][1], argv[3], argv[4]};
    if ((command.action == 'r' || command.action == 'd') && !*command.text) {
        fprintf(stderr, "Пустой шаблон поиска\n");
        return 1;
    }

    char *path = realpath(argv[1], NULL);
    if (!path) {
        perror(argv[1]);
        return 1;
    }
    int ok = edit_file(path, &command);
    free(path);
    return ok ? 0 : 1;
}
