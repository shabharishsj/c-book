#ifndef TEACHER_V1_H
#define TEACHER_V1_H

#include "room-v1.h"

struct teacher {
    const char *name;
    struct room home;
};

#endif
