#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool just_pressed(bool down)
{
    static bool was_down = false;
    bool result = down && !was_down;

    was_down = down;
    return result;
}

int main(void)
{
    assert(!just_pressed(false));
    assert(just_pressed(true));
    assert(!just_pressed(true));
    assert(!just_pressed(false));
    assert(just_pressed(true));
    printf("All tests passed.\n");
    return 0;
}
