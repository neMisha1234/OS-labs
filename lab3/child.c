#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include "shared.h"

int is_vowel(char letter) {
    const char vowels[] = "aeiouyAEIOUY";
    for (int i = 0; vowels[i] != '\0'; i++) {
        if (letter == vowels[i]) {
            return 1;
        }
    }
    return 0;
}

size_t transform(char *str, size_t len) {
    size_t write_index = 0;
    for (size_t read_index = 0; read_index < len; read_index++) {
        if (is_vowel(str[read_index]) == 0) {
            str[write_index] = str[read_index];
            write_index++;
        }
    }
    return write_index;
}

int write_all(int fd, const char *buffer, size_t length) {
    while (length > 0) {
        ssize_t written = write(fd, buffer, length);
        if (written < 0 && errno == EINTR) {
            continue;
        }
        if (written <= 0) {
            return -1;
        }
        buffer += written;
        length -= (size_t)written;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        return 1;
    }
    int fd = shm_open(argv[1], O_RDWR, 0);
    if (fd < 0) {
        perror("shm_open");
        return 1;
    }
    struct shared_data *data = mmap(NULL, sizeof(*data), PROT_READ | PROT_WRITE,
                                   MAP_SHARED, fd, 0);
    close(fd);
    if (data == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    sem_t *empty = sem_open(argv[2], 0);
    sem_t *full = sem_open(argv[3], 0);
    int result = 0;
    if (empty == SEM_FAILED || full == SEM_FAILED) {
        perror("sem_open");
        result = 1;
    } else {
        for (;;) {
            int res;
            do {
                res = sem_wait(full);
            } while (res < 0 && errno == EINTR);
            if (res < 0) {
                perror("sem_wait");
                result = 1;
                break;
            }
            if (data->finished) {
                break;
            }
            size_t length = transform(data->buffer, data->length);
            if (write_all(STDOUT_FILENO, data->buffer, length) < 0) {
                perror("write");
                result = 1;
                break;
            }
            if (sem_post(empty) < 0) {
                perror("sem_post");
                result = 1;
                break;
            }
        }
    }
    if (empty != SEM_FAILED) {
        sem_close(empty);
    }
    if (full != SEM_FAILED) {
        sem_close(full);
    }
    munmap(data, sizeof(*data));
    return result;
}
