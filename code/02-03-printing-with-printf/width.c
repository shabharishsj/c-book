#include <stdio.h>

int main(void)
{
    printf("|%d|\n", 42);
    printf("|%6d|\n", 42);
    printf("|%-6d|\n", 42);
    printf("|%06d|\n", 42);
    printf("|%2d|\n", 12345);
    return 0;
}
