#include <stdio.h>

int main(void)
{
    int number = 10;

    printf("| dec |  hex |\n");
    printf("| %3d | 0x%02x |\n", number, number);
    number = 60;
    printf("| %3d | 0x%02x |\n", number, number);
    number = 255;
    printf("| %3d | 0x%02x |\n", number, number);
    return 0;
}
