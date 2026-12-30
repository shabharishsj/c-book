#include <stdio.h>

static int ticket(void)
{
    static int first = 10;
    static int second = 10;

    first++;
    second++;
    return first + second;
}

int main(void)
{
    ticket();
    ticket();
    printf("%d\n", ticket());
    return 0;
}
