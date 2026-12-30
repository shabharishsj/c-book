#ifndef ROOM_H
#define ROOM_H

struct teacher;                         /* only announced */

struct room {
    int number;
    struct teacher *in_charge;
};

void room_give_to(struct room *r, struct teacher *t);

#endif
