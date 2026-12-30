#include <stdio.h>

static int discount(int total)
{
    if (total > 500) {
        return 20;
    }
    if (total > 100) {
        return 10;
    }
    return 5;
}

int main(void)
{
    printf("%d %d %d\n", discount(50), discount(200), discount(600));
    return 0;
}
