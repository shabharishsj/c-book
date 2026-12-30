#include <stdio.h>

enum { MAX = 1000 };

/* Average of each number and its neighbours.
   out and in must not overlap. */
static void smooth(double *restrict out, const int *restrict in, int n)
{
    for (int i = 0; i < n; i++) {
        double sum = in[i];
        int count = 1;

        if (i > 0) {
            sum += in[i - 1];
            count++;
        }
        if (i + 1 < n) {
            sum += in[i + 1];
            count++;
        }
        out[i] = sum / count;
    }
}

int main(void)
{
    static int numbers[MAX];
    static double result[MAX];
    int n = 0;

    while (n < MAX && scanf("%d", &numbers[n]) == 1) {
        n++;
    }
    if (n == 0) {
        printf("nothing to do\n");
        return 0;
    }
    smooth(result, numbers, n);
    for (int i = 0; i < n; i++) {
        printf("%s%.1f", i == 0 ? "" : " ", result[i]);
    }
    printf("\n");
    return 0;
}
