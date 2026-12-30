#include <stdio.h>

int main(void)
{
    int temperature = 31;
    int limit = 30;

    printf("%d\n", temperature > limit);
    printf("%d\n", temperature < limit);
    printf("%d\n", temperature == limit);
    printf("%d\n", temperature != limit);
    return 0;
}
