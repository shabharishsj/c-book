#include <stdio.h>

int main(void)
{
    int degrees[] = {12, 15, 21, 24, 19, 14, 9};
    int days = (int)(sizeof degrees / sizeof degrees[0]);

    for (int i = 1; i < days; i++) {
        printf("%+d ", degrees[i] - degrees[i - 1]);
    }
    printf("\n");
    return 0;
}
