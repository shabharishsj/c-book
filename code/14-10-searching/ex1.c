#include <stdio.h>

int main(void)
{
    const int items[] = {1, 4, 4, 4, 9, 12, 15, 20};
    int low = 0;
    int high = 8;

    while (low < high) {
        int middle = low + (high - low) / 2;

        printf("%d ", items[middle]);
        if (items[middle] < 5) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    printf("-> %d\n", low);
    return 0;
}
