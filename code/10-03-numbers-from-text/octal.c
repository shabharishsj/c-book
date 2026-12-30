#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *const rooms[] = {"7", "010", "08"};

    for (int i = 0; i < 3; i++) {
        printf("room %-4s -> %ld\n", rooms[i], strtol(rooms[i], NULL, 0));
    }
    return 0;
}
