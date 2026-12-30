#include <stdio.h>

int main(void)
{
    int x = 100;
    int y = 0;

    for (int i = 1; i <= 7; i++) {
        x -= i;
        y += i - 1;
    }

    printf("%d\n", x + y);
    return 0;
}
