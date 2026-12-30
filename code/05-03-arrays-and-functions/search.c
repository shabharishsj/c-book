#include <stdio.h>

/* Hands back the index of the first match, or -1. */
int find(const int list[], int count, int wanted)
{
    for (int i = 0; i < count; i++) {
        if (list[i] == wanted) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    int rooms[] = {101, 104, 109, 212};

    printf("%d\n", find(rooms, 4, 109));
    printf("%d\n", find(rooms, 4, 300));
    return 0;
}
