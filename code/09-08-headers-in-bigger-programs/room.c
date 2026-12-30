#include "room.h"

void room_give_to(struct room *r, struct teacher *t)
{
    r->in_charge = t;
}
