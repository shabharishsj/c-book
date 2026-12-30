#include <stdio.h>
#include <time.h>

int main(void)
{
    clock_t start = clock();

    for (int i = 0; i < 100000000; i++) {
        /* a hundred million times nothing */
    }
    printf("%.0f ms\n", 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
