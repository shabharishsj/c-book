#include <stdio.h>
#include <stdlib.h>

_Noreturn void fail(int code)
{
    printf("Error %d. The program ends.\n", code);
    exit(1);
}

int divide(int a, int b)
{
    if (b != 0) {
        return a / b;
    }
    fail(7);
}

int main(void)
{
    printf("%d\n", divide(8, 2));
    printf("%d\n", divide(8, 0));
    return 0;
}
