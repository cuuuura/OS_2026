#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>
#include <string.h>
#include "shared.h"

/*ЛР3: схема ЛР1, но вместо каналов — именованная shared memory (shm_open + ftruncate + mmap)
и один именованный семафор-мьютекс (начальное значение 1) с busy wait, как в примере
преподавателя. Родительский и дочерний процесс — разные программы (fork + execve).
Первой строкой пользователь вводит имя файла, оно передается дочернему процессу через argv.
Имена shm и семафора строятся из pid родителя, чтобы экземпляры пар не конфликтовали.
Результаты дочерний процесс пишет в созданный им файл.

4 вариант) Пользователь вводит команды вида: «число число число<endline>». Далее эти числа
передаются от родительского процесса в дочерний. Дочерний процесс производит деление
первого числа, на последующие, а результат выводит в файл. Если происходит деление на 0, то
тогда дочерний и родительский процесс завершают свою работу. Проверка деления на 0 должна
осуществляться на стороне дочернего процесса. Числа имеют тип float. Количество чисел может
быть произвольным.*/

void make_name(const char *prefix, pid_t pid, char *res) {
    int len = strlen(prefix);
    memcpy(res, prefix, len);

    char tmp[16];
    int t = 0;
    long x = pid;
    while (x > 0) {
        tmp[t++] = '0' + x % 10;
        x /= 10;
    }
    while (t > 0) res[len++] = tmp[--t];
    res[len] = '\0';
}

int main(void) {
    char filename[4096];
    ssize_t n;

    write(1, "Enter filename: ", 16);
    n = read(0, filename, sizeof(filename) - 1);
    if (n <= 0) _exit(1);
    if (filename[n-1] == '\n') n--;
    filename[n] = '\0';

    pid_t me = getpid();
    char shm_name[64], sem_name[64];
    make_name("/lab3_shm_", me, shm_name);
    make_name("/lab3_sem_", me, sem_name);

    int shm = shm_open(shm_name, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (shm < 0) {
        write(2, "error: shm_open\n", 16);
        _exit(2);
    }

    if (ftruncate(shm, sizeof(struct shared)) < 0) {
        write(2, "error: ftruncate\n", 17);
        shm_unlink(shm_name);
        _exit(3);
    }

    struct shared *mem = mmap(NULL, sizeof(struct shared), PROT_READ | PROT_WRITE, MAP_SHARED, shm, 0);
    if (mem == MAP_FAILED) {
        write(2, "error: mmap\n", 12);
        shm_unlink(shm_name);
        _exit(4);
    }

    sem_unlink(sem_name);
    sem_t *sem = sem_open(sem_name, O_CREAT | O_RDWR, 0600, 1);
    if (sem == SEM_FAILED) {
        write(2, "error: sem_open\n", 16);
        shm_unlink(shm_name);
        _exit(5);
    }

    mem->state = ST_IDLE;
    mem->status = '1';
    mem->alive = 1;

    pid_t child = fork();
    if (child < 0) {
        write(2, "error: fork\n", 12);
        shm_unlink(shm_name);
        sem_unlink(sem_name);
        _exit(6);
    }

    if (child == 0) {
        char *args[] = {"./child", filename, shm_name, sem_name, NULL};
        extern char **environ;
        execve(args[0], args, environ);

        write(2, "execve failed\n", 14);
        sem_wait(sem);
        mem->alive = 0;
        sem_post(sem);
        _exit(7);
    }

    char buf[DATA_SIZE];
    char status = '1';
    const char *msg = "Input line <num num num>:\n";

    write(1, msg, strlen(msg));
    while ((n = read(0, buf, sizeof(buf) - 1)) > 0) {
        sem_wait(sem);
        memcpy(mem->data, buf, n);
        mem->data[n] = '\0';
        mem->state = ST_REQUEST;
        sem_post(sem);

        int got = 0;
        while (!got) {
            sem_wait(sem);
            if (mem->state == ST_ANSWER) {
                status = mem->status;
                mem->state = ST_IDLE;
                got = 1;
            } else if (!mem->alive) {
                status = '2';
                got = 1;
            }
            sem_post(sem);

            /* страховка от любой смерти child (крах, kill, ошибки старта),
               которую флаг alive не успел выставить */
            if (!got && waitpid(child, NULL, WNOHANG) == child) {
                status = '2';
                got = 1;
            }
        }

        if (status == '0' || status == '2') break;

        write(1, msg, strlen(msg));
    }

    if (status == '1') {
        sem_wait(sem);
        mem->state = ST_EXIT;
        sem_post(sem);
    }

    waitpid(child, NULL, 0);

    sem_close(sem);
    sem_unlink(sem_name);
    munmap(mem, sizeof(struct shared));
    close(shm);
    shm_unlink(shm_name);

    if (status == '2') _exit(10);
    return 0;
}