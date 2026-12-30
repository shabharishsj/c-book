#include <stdio.h>

int main(void)
{
    int degrees[] = {12, 15, 21, 24, 19, 14, 9};
    int days = (int)(sizeof degrees / sizeof degrees[0]);

    printf("%d days\n", days);
    return 0;
}
