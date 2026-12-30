#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    srand(99);

    int a = rand();

    srand(99);

    int b = rand();

    printf("%d\n", a == b);

    int smallest = 1000;
    int largest = -1000;

    for (int i = 0; i < 100000; i++) {
        int n = 10 + rand() % 5;

        smallest = n < smallest ? n : smallest;
        largest = n > largest ? n : largest;
    }
    printf("%d to %d\n", smallest, largest);
    return 0;
}
