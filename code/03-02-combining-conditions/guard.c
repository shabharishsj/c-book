#include <stdio.h>

int main(void)
{
    int total = 90;
    int count = 0;

    if (count != 0 && total / count >= 50) {
        printf("A good average.\n");
    } else {
        printf("No data, or a poor average.\n");
    }
    return 0;
}
