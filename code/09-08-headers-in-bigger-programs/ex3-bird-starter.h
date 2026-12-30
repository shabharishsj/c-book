#ifndef BIRD_H
#define BIRD_H

#include "ex3-tree-starter.h"

struct bird {
    const char *name;
    struct tree *place;
};

static void bird_print(const struct bird *b)
{
    printf("%s sits on %s\n", b->name, b->place->name);
}

#endif
