#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include "shared.h"

#define MAP_PATH "server.map"

static void wr(const char *s) { write(1, s, strlen(s)); }

static struct shared *mem;
static struct client *me;

static void drain_inbox(void) {
    sem_wait(&mem->lock);
    struct inbox *b = &me->in;
    while (b->head != b->tail) {
        wr("["); wr(b->m[b->head].from); wr("] "); wr(b->m[b->head].text); wr("\n");
        b->head = (b->head + 1) % MAX_MSGS;
    }
    sem_post(&mem->lock);
}

static void logout(void) {
    sem_wait(&mem->lock);
    me->req_type = REQ_LOGOUT;
    sem_post(&mem->lock);
}

static void handle_line(char *line) {
    char *cmd = strtok(line, " \t");
    if (!cmd) return;

    if (strcmp(cmd, "exit") == 0) { logout(); exit(0); }

    char *rest = strtok(NULL, "\n");
    if (!rest) { wr("usage: send <login> <text> | search <text> | exit\n"); return; }

    if (strcmp(cmd, "send") == 0) {
        char *to = strtok(rest, " \t");
        if (!to) { wr("usage: send <login> <text>\n"); return; }
        char *text = to + strlen(to) + 1;
        while (*text == ' ' || *text == '\t') text++;
        if (*text == 0) { wr("usage: send <login> <text>\n"); return; }
        sem_wait(&mem->lock);
        strncpy(me->req_to, to, LOGIN_LEN - 1); me->req_to[LOGIN_LEN - 1] = 0;
        strncpy(me->req_text, text, TEXT_LEN - 1); me->req_text[TEXT_LEN - 1] = 0;
        me->req_type = REQ_SEND;
        sem_post(&mem->lock);
    } else if (strcmp(cmd, "search") == 0) {
        while (*rest == ' ' || *rest == '\t') rest++;
        if (*rest == 0) { wr("usage: search <text>\n"); return; }
        sem_wait(&mem->lock);
        strncpy(me->req_text, rest, TEXT_LEN - 1); me->req_text[TEXT_LEN - 1] = 0;
        me->req_type = REQ_SEARCH;
        sem_post(&mem->lock);
    } else {
        wr("unknown command; use: send <login> <text> | search <text> | exit\n");
    }
}

int main(void) {
    int fd = open(MAP_PATH, O_RDWR);
    if (fd < 0) { write(2, "error: server is not running\n", 29); return 1; }
    mem = mmap(NULL, sizeof(struct shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) { write(2, "error: mmap\n", 12); return 1; }

    char buf[256];
    wr("login: ");
    ssize_t n = read(0, buf, sizeof(buf) - 1);
    if (n <= 0) return 1;
    if (buf[n - 1] == '\n') n--;
    buf[n] = 0;
    if (n == 0 || n >= LOGIN_LEN) { wr("bad login\n"); return 1; }

    sem_wait(&mem->lock);
    int slot = -1;
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (!mem->cl[i].active) { slot = i; break; }
    if (slot < 0) { sem_post(&mem->lock); wr("server full\n"); return 1; }
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (mem->cl[i].active && strcmp(mem->cl[i].login, buf) == 0) {
            sem_post(&mem->lock); wr("login busy\n"); return 1;
        }
    me = &mem->cl[slot];
    strcpy(me->login, buf);
    me->pid = getpid();
    me->in.head = me->in.tail = 0;
    me->req_type = REQ_NONE;
    me->active = 1;
    sem_post(&mem->lock);

    wr("commands: send <login> <text> | search <text> | exit\n");
    fcntl(0, F_SETFL, fcntl(0, F_GETFL, 0) | O_NONBLOCK);

    char line[TEXT_LEN + 64];
    int llen = 0;
    for (;;) {
        char b[256];
        ssize_t r = read(0, b, sizeof(b));
        if (r > 0) {
            for (ssize_t i = 0; i < r; i++) {
                if (b[i] == '\n') {
                    line[llen] = 0;
                    handle_line(line);
                    llen = 0;
                } else if (llen < (int)sizeof(line) - 1) {
                    line[llen++] = b[i];
                }
            }
        } else if (r == 0) {   
            logout();
            break;
        }
        drain_inbox();
        usleep(50000);
    }
    return 0;
}