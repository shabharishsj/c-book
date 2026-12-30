#include <stdio.h>

int main(void)
{
    for (int low = 0, high = 5; low < high; low++, high--) {
        printf("%d %d\n", low, high);
    }
    return 0;
}
