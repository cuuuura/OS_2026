#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/mman.h>
#include "shared.h"

#define MAP_PATH "server.map"
#define HIST_FILE "history.log"
#define SEARCH_LIMIT 10

static void wr(const char *s) { write(1, s, strlen(s)); }

static void push_msg(struct client *c, const char *from, const char *text) {
    struct inbox *b = &c->in;
    strncpy(b->m[b->tail].from, from, LOGIN_LEN - 1);
    b->m[b->tail].from[LOGIN_LEN - 1] = 0;
    strncpy(b->m[b->tail].text, text, TEXT_LEN - 1);
    b->m[b->tail].text[TEXT_LEN - 1] = 0;
    b->tail = (b->tail + 1) % MAX_MSGS;
    if (b->tail == b->head)
        b->head = (b->head + 1) % MAX_MSGS;
}

static struct client *find_by_login(struct shared *mem, const char *login) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (mem->cl[i].active && strcmp(mem->cl[i].login, login) == 0)
            return &mem->cl[i];
    return NULL;
}

static void hist_append(int fd, const char *from, const char *to, const char *text) {
    char line[512];
    strcpy(line, from); strcat(line, " -> "); strcat(line, to);
    strcat(line, ": "); strcat(line, text); strcat(line, "\n");
    write(fd, line, strlen(line));
}

static void do_search(struct client *me, const char *query) {
    int fd = open(HIST_FILE, O_RDONLY);
    if (fd < 0) { push_msg(me, "server", "history is empty"); return; }

    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) { close(fd); push_msg(me, "server", "search failed"); return; }
    for (;;) {
        ssize_t r = read(fd, buf + len, cap - len - 1);
        if (r <= 0) break;
        len += r;
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); close(fd); push_msg(me, "server", "search failed"); return; }
            buf = nb;
        }
    }
    buf[len] = 0;

    int found = 0;
    char *p = buf;
    while (*p && found < SEARCH_LIMIT) {
        char *eol = strchr(p, '\n');
        if (eol) *eol = 0;
        if (strstr(p, query)) { push_msg(me, "history", p); found++; }
        if (!eol) break;
        p = eol + 1;
    }
    if (found == 0) push_msg(me, "server", "nothing found");
    free(buf);
    close(fd);
}

int main(void) {
    int fd = open(MAP_PATH, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) { write(2, "error: open map\n", 16); return 1; }
    if (ftruncate(fd, sizeof(struct shared)) < 0) { write(2, "error: ftruncate\n", 17); return 1; }

    struct shared *mem = mmap(NULL, sizeof(struct shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) { write(2, "error: mmap\n", 12); return 1; }

    memset(mem, 0, sizeof(struct shared));
    sem_init(&mem->lock, 1, 1);

    int hfd = open(HIST_FILE, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (hfd < 0) { write(2, "error: open history\n", 20); return 1; }

    wr("server started\n");
    for (;;) {
        sem_wait(&mem->lock);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            struct client *c = &mem->cl[i];
            if (c->active && kill(c->pid, 0) < 0 && errno == ESRCH) {
                c->active = 0; 
                continue;
            }
            if (!c->active || c->req_type == REQ_NONE) continue;

            if (c->req_type == REQ_SEND) {
                struct client *dst = find_by_login(mem, c->req_to);
                if (dst) {
                    push_msg(dst, c->login, c->req_text);
                    hist_append(hfd, c->login, c->req_to, c->req_text);
                } else {
                    char err[64];
                    strcpy(err, "user not found: ");
                    strncat(err, c->req_to, 40);
                    push_msg(c, "server", err);
                }
            } else if (c->req_type == REQ_SEARCH) {
                do_search(c, c->req_text);
            } else if (c->req_type == REQ_LOGOUT) {
                c->active = 0;
            }
            c->req_type = REQ_NONE;
        }
        sem_post(&mem->lock);
        usleep(20000);
    }
    return 0;
}