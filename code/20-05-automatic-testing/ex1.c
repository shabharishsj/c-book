#include <stdio.h>

int main(void)
{
    const int results[] = {1, 0, 1, 1, 0};      /* 1: passed, 0: failed */
    int failed = 0;

    for (int i = 0; i < 5; i++) {
        if (results[i] == 0) {
            failed++;
            printf("test %d failed\n", i + 1);
        }
    }
    printf("%d of 5 failed\n", failed);
    return failed == 0 ? 0 : 1;
}
