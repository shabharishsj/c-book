#include <stdio.h>

#define SIZE (2 + 3)
#define GREETING "Hello" " " "there"

int main(void)
{
    int area = SIZE * SIZE;

    printf("%s %d\n", GREETING, area);
    return 0;
}
