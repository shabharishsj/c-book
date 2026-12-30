#include <stdio.h>

int find(const int list[], int count, int wanted)
{
    for (int i = 0; i < count; i++) {
        if (list[i] == wanted) {
            return i;
        } else {
            return -1;
        }
    }
    return -1;
}

int main(void)
{
    int rooms[] = {101, 104, 109, 212};

    printf("%d\n", find(rooms, 4, 109));
    return 0;
}
