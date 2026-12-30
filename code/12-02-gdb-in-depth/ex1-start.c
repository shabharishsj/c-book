#include <stdio.h>

int main(void)
{
    int x = 5;

    for (int i = 0; i < 4; i++) {
        x = x > 3 ? x - 2 : 3;
    }
    printf("%d\n", x);
    return 0;
}
