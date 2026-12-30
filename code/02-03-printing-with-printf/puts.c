#include <stdio.h>

int main(void)
{
    puts("No gaps, no backslash n.");
    int count = printf("Hello\n");
    printf("%d\n", count);
    return 0;
}
