#include <stdio.h>

struct box {
    int slots[4];
    int limit;
};

static void fill(int *slots, int count)
{
    for (int i = 0; i <= count; i++) {
        slots[i] = i * 10;
    }
}

int main(void)
{
    struct box b = {{0}, 100};

    fill(b.slots, 4);
    printf("limit %d\n", b.limit);
    return 0;
}
