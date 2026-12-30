#include <stdio.h>

int main(void)
{
    int width = 8;

    printf("|%+d|%+d|\n", 5, -5);
    printf("|% d|% d|\n", 5, -5);
    printf("|%#x|\n", 255);
    printf("|%*d|\n", width, 42);
    printf("|%.4d|\n", 42);
    printf("|%.3s|\n", "Wednesday");
    return 0;
}
