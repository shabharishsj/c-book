#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int height_cm = 150;
    int age = 11;
    bool with_adult = false;

    bool may_ride = (height_cm >= 140 && age >= 10) || with_adult;

    printf("may ride: %d\n", may_ride);
    return 0;
}
