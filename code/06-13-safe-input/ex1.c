#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *text = " 15,20;-3";
    char *end = NULL;

    long a = strtol(text, &end, 10);
    printf("%ld [%s]\n", a, end);
    long b = strtol(end + 1, &end, 10);
    printf("%ld [%s]\n", b, end);
    long c = strtol(end + 1, &end, 10);
    printf("%ld [%s]\n", c, end);
    return 0;
}
