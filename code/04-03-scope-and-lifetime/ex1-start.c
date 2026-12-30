#include <stdio.h>

int x = 1;

void show(void)
{
    printf("%d\n", x);
}

int main(void)
{
    int x = 2;

    if (x == 2) {
        int x = 3;
        printf("%d\n", x);
    }
    printf("%d\n", x);
    show();
    return 0;
}
