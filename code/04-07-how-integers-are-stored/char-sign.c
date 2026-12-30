#include <limits.h>
#include <stdio.h>

int main(void)
{
    char c = (char)200;

    printf("char goes from %d to %d\n", CHAR_MIN, CHAR_MAX);
    printf("%d\n", c);
    return 0;
}
