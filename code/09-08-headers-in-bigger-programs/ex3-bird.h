#ifndef BIRD_H
#define BIRD_H

struct tree;

struct bird {
    const char *name;
    struct tree *place;
};

void bird_print(const struct bird *b);

#endif
