#include <stdio.h>

static int discount(int total)
{
    int percent = 0;

    if (total > 100) {
        percent = 10;
    }
    if (total > 500) {
        percent = 20;
    } else {
        percent = 5;
    }
    return percent;
}

int main(void)
{
    printf("%d %d %d\n", discount(50), discount(200), discount(600));
    return 0;
}
