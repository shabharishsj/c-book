#include <stdio.h>
#include "ex3-tree.h"
#include "ex3-bird.h"

int main(void)
{
    struct tree oak = {.name = "oak", .bird = {.name = "robin"}};

    oak.bird.place = &oak;
    bird_print(&oak.bird);
    printf("%s has %s\n", oak.name, oak.bird.name);
    return 0;
}
