#include <stdio.h>

int main(void)
{
    int n = 1;

    if (n++ == 1 && n == 2) {
        printf("n is now %d\n", n);
    }
    return 0;
}
