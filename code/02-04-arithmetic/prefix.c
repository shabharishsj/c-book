#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 5;

    int old_value = a++;
    int new_value = ++b;

    printf("a is %d, and we got %d\n", a, old_value);
    printf("b is %d, and we got %d\n", b, new_value);
    return 0;
}
