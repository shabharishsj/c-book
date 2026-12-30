#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int people = 8;
    int max_people = 8;

    bool lift_may_go = people < max_people;

    printf("lift may go: %d\n", lift_may_go);
    return 0;
}
