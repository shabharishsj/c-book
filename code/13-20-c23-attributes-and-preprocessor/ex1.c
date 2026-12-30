#include <stdio.h>

#define SHOW(name, ...) \
    printf(name " (" __VA_OPT__("%d") ")\n" __VA_OPT__(,) __VA_ARGS__)

int main(void)
{
    SHOW("start");
    SHOW("pump", 3);
    return 0;
}
