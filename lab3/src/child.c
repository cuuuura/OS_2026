#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <math.h>
#include <sys/mman.h>
#include <semaphore.h>
#include "shared.h"

#define EPS 1e-6f

int ftostr(float x, char * res) {
    int len = 0;
    int start = 0;
    if (fabsf(x) < EPS) {
        res[len++] = '0';
        res[len++] = '.';
        for (int k = 0; k < 6; k++) res[len++] = '0';
    }
    else {
        if (x < 0) {
            res[len++] = '-';
            x = -x;
            start = 1;
        }

        int int_part = (int)x;
        float float_part = x - int_part + 5e-7f;
        if (int_part == 0) {
            res[len++] = '0';
        }
        else {
            while (int_part > 0) {
                res[len++] = '0' + int_part % 10;
                int_part /= 10;
            }

            int t;
            int count = len - start;
            int left, right;
            for(int j = 0; j < count / 2; j++) {
            left = start + j;
            right = len - 1 - j;
                t = res[left];
            res[left] = res[right];
            res[right] = t;
            }
        }
        res[len++] = '.';

        float_part *= 10;
        int_part = float_part / 1;
        if (int_part > 9) int_part = 9;
        float_part -= int_part;
        for (int k = 0; k < 6; k++) {
            res[len++] = int_part + '0';
            float_part *= 10;
            int_part = float_part / 1;
            if (int_part > 9) int_part = 9;
            float_part -= int_part;
        }
    }

    res[len] = '\0';
    return len;
}

int main(int argc, char *argv[]) {
    if (argc < 4) { write(2, "Not enough args\n", 16); _exit(1); }

    int fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { write(2, "Can't open file\n", 16); _exit(2); }

    int shm = shm_open(argv[2], O_RDWR, 0);
    if (shm < 0) { write(2, "error: shm_open\n", 16); _exit(3); }

    struct shared *mem = mmap(NULL, sizeof(struct shared), PROT_READ | PROT_WRITE, MAP_SHARED, shm, 0);
    if (mem == MAP_FAILED) { write(2, "error: mmap\n", 12); _exit(4); }

    sem_t *sem = sem_open(argv[3], 0);
    if (sem == SEM_FAILED) { write(2, "error: sem_open\n", 16); _exit(5); }

    char *token;
    char str_result[64];
    float other, result;
    int len;
    int running = 1;

    while (running) {
        sem_wait(sem);

        if (mem->state == ST_EXIT) {
            mem->alive = 0;
            running = 0;
        }
        else if (mem->state == ST_REQUEST) {
            token = strtok(mem->data, " \t\n");
            if (token == NULL) {
                mem->status = '1';
                mem->state = ST_ANSWER;
                sem_post(sem);
                continue;
            }

            result = strtof(token, NULL);

            while ((token = strtok(NULL, " \t\n")) != NULL) {
                other = strtof(token, NULL);
                if (fabsf(other) < EPS) {
                    mem->status = '2';
                    mem->state = ST_ANSWER;
                    mem->alive = 0;
                    sem_post(sem);
                    close(fd);
                    _exit(10);
                }
                result /= other;
            }

            len = ftostr(result, str_result);
            write(fd, str_result, len);
            write(fd, "\n", 1);

            mem->status = '1';
            mem->state = ST_ANSWER;
        }

        sem_post(sem);
    }

    close(fd);
    munmap(mem, sizeof(struct shared));
    sem_close(sem);
    close(shm);
    return 0;
}