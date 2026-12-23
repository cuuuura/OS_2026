#ifndef SHARED_H
#define SHARED_H

#include <semaphore.h>
#include <sys/types.h>

#define MAX_CLIENTS 8
#define MAX_MSGS 16
#define LOGIN_LEN 32
#define TEXT_LEN 224

#define REQ_NONE 0
#define REQ_SEND 1
#define REQ_SEARCH 2
#define REQ_LOGOUT 3

struct msg {
    char from[LOGIN_LEN];
    char text[TEXT_LEN];
};

struct inbox {
    struct msg m[MAX_MSGS];
    int head;                 
    int tail;                
};

struct client {
    char login[LOGIN_LEN];
    pid_t pid;
    int active;

    int req_type;         
    char req_to[LOGIN_LEN];
    char req_text[TEXT_LEN];

    struct inbox in;
};

struct shared {
    sem_t lock;              
    struct client cl[MAX_CLIENTS];
};

#endif