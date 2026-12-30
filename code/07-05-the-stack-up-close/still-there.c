#include <stdint.h>
#include <stdio.h>

static uintptr_t place;

void leave_something(void)
{
    int secret = 1234;

    place = (uintptr_t)&secret;
    printf("secret is %d\n", secret);
}

int main(void)
{
    leave_something();
    printf("the place %s\n", place != 0 ? "is known" : "is unknown");
    return 0;
}
