#ifndef TEACHER_H
#define TEACHER_H

#include "room.h"                       /* needed: a whole room is in here */

struct teacher {
    const char *name;
    struct room home;
};

#endif
