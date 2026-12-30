#include <stdio.h>
#include <stdlib.h>

/* 0 if it is not a number */
static int read_price(const char *text)
{
    return (int)strtol(text, NULL, 10);
}

int main(void)
{
    int total = read_price("250") + read_price("1OO") + read_price("30");

    printf("total %d\n", total);
    return 0;
}
