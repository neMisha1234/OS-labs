#include "common.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void write_text(int fd, const char *text)
{
    size_t left = strlen(text);
    while (left > 0) {
        ssize_t n = write(fd, text, left);
        if (n < 0 && errno == EINTR) {
            continue;
        }
        if (n <= 0) {
            _exit(EXIT_FAILURE);
        }
        text += n;
        left -= (size_t)n;
    }
}

static int positive_int(const char *token)
{
    if (token == NULL) {
        return 0;
    }
    char *end;
    errno = 0;
    long value = strtol(token, &end, 10);
    if (errno == ERANGE || *end != '\0' || value < 1 || value > INT_MAX) {
        return 0;
    }
    return (int)value;
}

static void handle_line(char *line, const struct contracts *functions,
                        void (*switch_implementation)(void *), void *context)
{
    const char *spaces = " \t\r\n\v\f";
    const char *command = strtok(line, spaces);
    if (command == NULL) {
        return;
    }
    const char *first = strtok(NULL, spaces);
    const char *second = strtok(NULL, spaces);
    const char *extra = strtok(NULL, spaces);
    char result[64];

    if (strcmp(command, "0") == 0 && first == NULL) {
        if (switch_implementation != NULL) {
            switch_implementation(context);
        } else {
            write_text(STDERR_FILENO, "Команда 0 доступна в программе runtime.\n");
        }
    } else if (strcmp(command, "1") == 0) {
        int a = positive_int(first);
        int b = positive_int(second);
        if (a == 0 || b < a || extra != NULL) {
            write_text(STDERR_FILENO, "Введи 1 a b, где 1 <= a <= b.\n");
            return;
        }
        int count = functions->prime_count(a, b);
        if (count < 0) {
            write_text(STDERR_FILENO, "Не удалось посчитать простые числа.\n");
            return;
        }
        snprintf(result, sizeof(result), "%d\n", count);
        write_text(STDOUT_FILENO, result);
    } else if (strcmp(command, "2") == 0) {
        int k = positive_int(first);
        if (k == 0 || second != NULL) {
            write_text(STDERR_FILENO, "Введи 2 k, где k >= 1.\n");
            return;
        }
        snprintf(result, sizeof(result), "%.9g\n", functions->pi(k));
        write_text(STDOUT_FILENO, result);
    } else {
        write_text(STDERR_FILENO, "Ожидается команда 0, 1 a b или 2 k.\n");
    }
}

int run_cli(const struct contracts *functions,
            void (*switch_implementation)(void *), void *context)
{
    char line[2048];
    size_t length = 0;
    int invalid = 0;

    for (;;) {
        char ch;
        ssize_t n = read(STDIN_FILENO, &ch, 1);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            write_text(STDERR_FILENO, "Ошибка чтения.\n");
            return EXIT_FAILURE;
        }
        if (n == 0 || ch == '\n') {
            if (invalid) {
                write_text(STDERR_FILENO, "Строка слишком длинная или содержит нулевой байт.\n");
            } else {
                line[length] = '\0';
                handle_line(line, functions, switch_implementation, context);
            }
            if (n == 0) {
                return EXIT_SUCCESS;
            }
            length = 0;
            invalid = 0;
        } else if (ch == '\0' || length == sizeof(line) - 1) {
            invalid = 1;
        } else {
            line[length++] = ch;
        }
    }
}
