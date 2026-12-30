#include <stdio.h>

int main(void)
{
    int first = 48;
    int second = 50;
    int third = 77;
    int needed = 50;

    int passed = (first >= needed) + (second >= needed) + (third >= needed);

    printf("passed: %d of 3\n", passed);
    printf("that is %.0f%%\n", passed * 100 / 3.0);
    return 0;
}
