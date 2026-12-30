#include <stdio.h>

enum { PARTS = 4, BRIDGES = 7 };

int main(void)
{
    /* 0: the large island, 1: north bank, 2: south bank, 3: the other island */
    const int bridges[BRIDGES][2] = {
        {0, 1}, {0, 1}, {0, 2}, {0, 2}, {0, 3}, {1, 3}, {2, 3},
    };
    int count[PARTS] = {0};
    int odd = 0;

    for (int i = 0; i < BRIDGES; i++) {
        count[bridges[i][0]]++;
        count[bridges[i][1]]++;
    }
    for (int p = 0; p < PARTS; p++) {
        printf("part %d: %d bridges\n", p, count[p]);
        odd += count[p] % 2;
    }
    printf("%d of them odd: %s\n", odd, odd > 2 ? "impossible" : "not excluded");
    return 0;
}
