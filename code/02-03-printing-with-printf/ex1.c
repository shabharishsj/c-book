#include <stdio.h>

int main(void)
{
    printf("[%5d]\n", 123);
    printf("[%-5d]\n", 123);
    printf("[%05d]\n", 123);
    printf("[%8.2f]\n", 2.71);
    printf("[%8.2f]\n", 2.5);
    return 0;
}
