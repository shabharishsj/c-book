#include <stdio.h>

/* the usual version, if nobody delivers another one */
__attribute__((weak)) const char *greeting(void)
{
    return "Hello";
}

int main(void)
{
    printf("%s\n", greeting());
    return 0;
}
