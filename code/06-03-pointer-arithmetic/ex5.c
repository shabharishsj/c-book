#include <assert.h>
#include <stdio.h>

/* to must have room for all values. Hands back the place behind the last one. */
int *merge(int *to, const int *a, const int *a_end, const int *b, const int *b_end)
{
    while (a < a_end && b < b_end) {
        if (*a <= *b) {
            *to = *a;
            a++;
        } else {
            *to = *b;
            b++;
        }
        to++;
    }
    while (a < a_end) {
        *to = *a;
        to++;
        a++;
    }
    while (b < b_end) {
        *to = *b;
        to++;
        b++;
    }
    return to;
}

int main(void)
{
    const int x[3] = {1, 4, 9};
    const int y[4] = {2, 3, 10, 12};
    int result[8] = {0};

    assert(merge(result, x, x, y, y) == result);
    assert(merge(result, x, x + 3, y, y) == result + 3);
    assert(result[2] == 9);
    assert(merge(result, x, x, y, y + 4) == result + 4);
    assert(result[3] == 12);
    assert(merge(result, x, x + 3, x, x + 3) == result + 6);
    assert(result[0] == 1 && result[1] == 1 && result[5] == 9);

    int *end = merge(result, x, x + 3, y, y + 4);

    printf("%td values:", end - result);
    for (const int *p = result; p < end; p++) {
        printf(" %d", *p);
    }
    printf("\n");
    return 0;
}
