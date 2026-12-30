#include <stdio.h>

void dive(int depth)
{
    int local = depth;

    printf("depth %d: %p\n", depth, (void *)&local);
    if (depth < 3) {
        dive(depth + 1);
    }
}

int main(void)
{
    dive(1);
    dive(1);
    return 0;
}
