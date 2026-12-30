#include <stdio.h>

int main(void)
{
    int people = 2147483647;
    int more = people + 1;

    printf("%d\n", more > people);
    printf("%d\n", people + 1 > people);
    return 0;
}
