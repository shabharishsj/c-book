#include "ex3-bird.h"

#include <stdio.h>
#include "ex3-tree.h"

void bird_print(const struct bird *b)
{
    printf("%s sits on %s\n", b->name, b->place->name);
}
