#include <stdio.h>

int calls = 0;    /* global, only to count */

int fibonacci(int n)
{
    calls++;
    if (n <= 2) {
        return 1;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int main(void)
{
    for (int n = 10; n <= 30; n += 10) {
        calls = 0;
        int result = fibonacci(n);
        printf("fibonacci(%d) = %d with %d calls\n", n, result, calls);
    }
    return 0;
}
