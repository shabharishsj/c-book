#include <stdio.h>

int main(void)
{
    int items[] = {3, 1, 4, 2};

    for (int i = 1; i < 4; i++) {
        int card = items[i];
        int k = i;

        while (k > 0 && items[k - 1] < card) {
            items[k] = items[k - 1];
            k--;
        }
        items[k] = card;
        printf("%d%d%d%d ", items[0], items[1], items[2], items[3]);
    }
    printf("\n");
    return 0;
}
