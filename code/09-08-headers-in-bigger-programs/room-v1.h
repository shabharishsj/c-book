#ifndef ROOM_V1_H
#define ROOM_V1_H

#include "teacher-v1.h"

struct room {
    int number;
    struct teacher *in_charge;
};

void room_give_to(struct room *r, struct teacher *t);

#endif
