#include <stdio.h>

__attribute__((constructor)) static void hello(void)
{
    printf("I was here first.\n");
}

int main(void)
{
    printf("This is main.\n");
    return 0;
}
