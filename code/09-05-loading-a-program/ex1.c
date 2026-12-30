#include <stdio.h>
#include <stdlib.h>

static void bye(void)
{
    printf("bye\n");
}

static void last(void)
{
    printf("last\n");
}

__attribute__((constructor)) static void early(void)
{
    printf("early\n");
    bye();
}

int main(void)
{
    printf("main\n");
    atexit(last);
    return 0;
}
