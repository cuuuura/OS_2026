#ifndef SHARED_H
#define SHARED_H

#define DATA_SIZE 4096

#define ST_IDLE 0
#define ST_REQUEST 1
#define ST_ANSWER 2
#define ST_EXIT 3

struct shared {
    char status;
    int state;
    int alive;
    char data[DATA_SIZE];
};

#endif