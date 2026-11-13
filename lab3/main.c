#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shared.h"

struct channel {
    char memory_name[NAME_SIZE];
    char empty_name[NAME_SIZE];
    char full_name[NAME_SIZE];
    struct shared_data *data;
    sem_t *empty;
    sem_t *full;
    pid_t pid;
    int memory_created;
};

/* 1: строка прочитана, 0: конец ввода, -1: ошибка. */
int read_line(char *buffer, size_t *length) {
    *length = 0;
    while (1) {
        errno = 0;
        int letter = getchar();
        if (letter == EOF) {
            if (ferror(stdin)) {
                if (errno == EINTR) {
                    clearerr(stdin);
                    continue;
                }
                return -1;
            }
            if (*length == 0) {
                return 0;
            }
            break;
        }
        if (letter == '\n') {
            break;
        }
        if (*length == BUFFER_SIZE) {
            fputs("Строка слишком длинная: максимум 256 байт\n", stderr);
            errno = EMSGSIZE;
            return -1;
        }
        buffer[*length] = (char)letter;
        (*length)++;
    }
    buffer[*length] = '\0';
    return 1;
}

int create_channel(struct channel *channel, int number) {
    long pid = (long)getpid();
    snprintf(channel->memory_name, NAME_SIZE, "/oslab3_%ld_%d", pid, number);
    snprintf(channel->empty_name, NAME_SIZE, "/oslab3_%ld_%d_empty", pid, number);
    snprintf(channel->full_name, NAME_SIZE, "/oslab3_%ld_%d_full", pid, number);

    int fd = shm_open(channel->memory_name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        return -1;
    }
    channel->memory_created = 1;
    if (ftruncate(fd, sizeof(struct shared_data)) < 0) {
        close(fd);
        return -1;
    }
    channel->data = mmap(NULL, sizeof(struct shared_data), PROT_READ | PROT_WRITE,
                         MAP_SHARED, fd, 0);
    close(fd);
    if (channel->data == MAP_FAILED) {
        return -1;
    }
    channel->empty = sem_open(channel->empty_name, O_CREAT | O_EXCL, 0600, 1);
    if (channel->empty == SEM_FAILED) {
        return -1;
    }
    channel->full = sem_open(channel->full_name, O_CREAT | O_EXCL, 0600, 0);
    if (channel->full == SEM_FAILED) {
        return -1;
    }
    return 0;
}

pid_t born_child(struct channel *channel, const char *filename) {
    pid_t pid = fork();
    if (pid != 0) {
        return pid;
    }
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("open output");
        _exit(1);
    }
    if (dup2(fd, STDOUT_FILENO) < 0) {
        perror("dup2");
        _exit(1);
    }
    if (fd != STDOUT_FILENO) {
        close(fd);
    }
    char *const args[] = {"./child", channel->memory_name,
                         channel->empty_name, channel->full_name, NULL};
    execv("./child", args);
    perror("execv");
    _exit(1);
}

int send_data(struct channel *channel, const char *buffer, size_t length, int finished) {
    int res;
    do {
        res = sem_wait(channel->empty);
    } while (res < 0 && errno == EINTR);
    if (res < 0) {
        return -1;
    }
    for (size_t i = 0; i < length; i++) {
        channel->data->buffer[i] = buffer[i];
    }
    channel->data->length = length;
    channel->data->finished = finished;
    return sem_post(channel->full);
}

/* Строка вместе с переводом строки передаётся за один раз. */
int send_line(struct channel *channel, char *line, size_t length) {
    line[length] = '\n';
    return send_data(channel, line, length + 1, 0);
}

void close_channel(struct channel *channel) {
    if (channel->data != MAP_FAILED) {
        munmap(channel->data, sizeof(*channel->data));
    }
    if (channel->empty != SEM_FAILED) {
        sem_close(channel->empty);
        sem_unlink(channel->empty_name);
    }
    if (channel->full != SEM_FAILED) {
        sem_close(channel->full);
        sem_unlink(channel->full_name);
    }
    if (channel->memory_created) {
        shm_unlink(channel->memory_name);
    }
}

int main(void) {
    struct channel channels[2];
    for (int i = 0; i < 2; i++) {
        channels[i].data = MAP_FAILED;
        channels[i].empty = SEM_FAILED;
        channels[i].full = SEM_FAILED;
        channels[i].pid = -1;
        channels[i].memory_created = 0;
    }
    char line[BUFFER_SIZE + 1];
    size_t length = 0;
    int result = 1;

    for (int i = 0; i < 2; i++) {
        int res = read_line(line, &length);
        if (res != 1 || length == 0) {
            fputs("Expected two nonempty output filenames\n", stderr);
            goto cleanup;
        }
        for (size_t j = 0; j < length; j++) {
            if (line[j] == '\0') {
                fputs("Invalid output filename\n", stderr);
                goto cleanup;
            }
        }
        if (create_channel(&channels[i], i) < 0) {
            perror("create channel");
            goto cleanup;
        }
        channels[i].pid = born_child(&channels[i], line);
        if (channels[i].pid < 0) {
            perror("fork");
            goto cleanup;
        }
    }

    int res;
    while (1) {
        res = read_line(line, &length);
        if (res != 1) {
            break;
        }
        int number = 0;
        if (length > 10) {
            number = 1;
        }
        struct channel *channel = &channels[number];
        if (send_line(channel, line, length) < 0) {
            perror("send line");
            goto cleanup;
        }
    }
    if (res < 0) {
        perror("read line");
        goto cleanup;
    }
    for (int i = 0; i < 2; i++) {
        if (send_data(&channels[i], NULL, 0, 1) < 0) {
            perror("send finish");
            goto cleanup;
        }
    }
    result = 0;
    for (int i = 0; i < 2; i++) {
        int status;
        pid_t pid;
        do {
            pid = waitpid(channels[i].pid, &status, 0);
        } while (pid < 0 && errno == EINTR);
        if (pid < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fputs("Child failed\n", stderr);
            result = 1;
        }
        if (pid > 0) {
            channels[i].pid = -1;
        }
    }

cleanup:
    for (int i = 0; i < 2; i++) {
        if (channels[i].pid > 0) {
            kill(channels[i].pid, SIGTERM);
            while (waitpid(channels[i].pid, NULL, 0) < 0 && errno == EINTR) {}
        }
        close_channel(&channels[i]);
    }
    return result;
}
