#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    for (int i = 0; i < 5; i++) {
        srand((unsigned)time(NULL));
        printf("%d ", rand() % 6 + 1);
    }
    printf("\n");
    return 0;
}
