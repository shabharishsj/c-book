#include <stdio.h>

static int find(const int list[], int count, int wanted)
{
    int place;

    for (int i = 0; i < count; i++) {
        if (list[i] == wanted) {
            place = i;
        }
    }
    return place;
}

int main(void)
{
    const int list[] = {4, 8, 15};

    printf("%d\n", find(list, 3, 15));
    printf("%d\n", find(list, 3, 99));
    return 0;
}
