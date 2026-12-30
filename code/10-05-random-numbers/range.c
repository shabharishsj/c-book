#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int low = 5;
    int high = 10;
    int smallest = 100;
    int largest = 0;

    for (int i = 0; i < 100000; i++) {
        int n = low + rand() % (high - low);

        smallest = n < smallest ? n : smallest;
        largest = n > largest ? n : largest;
    }
    printf("from %d to %d\n", smallest, largest);
    return 0;
}
