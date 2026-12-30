#include <stdio.h>
#include <string.h>

enum { LAST = 5 };

static int median(const int *values, int n)
{
    int sorted[LAST];

    memcpy(sorted, values, (size_t)n * sizeof *values);
    for (int i = 1; i < n; i++) {
        int card = sorted[i];
        int k = i;

        while (k > 0 && sorted[k - 1] > card) {
            sorted[k] = sorted[k - 1];
            k--;
        }
        sorted[k] = card;
    }
    return sorted[(n - 1) / 2];
}

int main(void)
{
    int ring[LAST];
    int count = 0;              /* never more than LAST */
    int next = 0;
    int value = 0;

    while (scanf("%d", &value) == 1) {
        ring[next] = value;
        next = (next + 1) % LAST;
        if (count < LAST) {
            count++;
        }
        printf("%d ", median(ring, count));
    }
    printf("\n");
    return 0;
}
