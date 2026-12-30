#include <stdio.h>

int main(void)
{
    printf("Tea %d\nCake %d\nTable for two %d\n", 3, 12, 105);
    printf("\n");
    printf("%-14s%4d\n", "Tea", 3);
    printf("%-14s%4d\n", "Cake", 12);
    printf("%-14s%4d\n", "Table for two", 105);
    return 0;
}
