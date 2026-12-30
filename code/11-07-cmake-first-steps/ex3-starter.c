#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

static int plants = 5;

static bool take_plant(void)
{
    if (plants == 0) {
        return false;
    }
    plants--;
    return true;
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        assert(take_plant());
    }
    printf("%d left\n", plants);
    return 0;
}
