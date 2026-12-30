#include <stdio.h>

#define LIMIT 3

int square(int x);

int main(void)
{
    /* the first few squares */
    for (int i = 1; i <= LIMIT; i++) {
        printf("%d ", square(i));
    }
    printf("\n");
    return 0;
}
