#include <stdio.h>

#define MINUTES(hours) (hours * 60)

int main(void)
{
    int evening = 1;

    printf("%d minutes\n", MINUTES(evening + 2));
    return 0;
}
