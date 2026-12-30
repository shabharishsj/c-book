#include <stdio.h>
#include <stdlib.h>

static void a(void)
{
    printf("A");
}

static void b(void)
{
    printf("B");
}

static void work(void)
{
    printf("C");
    exit(EXIT_SUCCESS);
}

int main(void)
{
    if (atexit(a) != 0 || atexit(b) != 0) {
        return EXIT_FAILURE;
    }
    work();
    printf("D");
    return EXIT_SUCCESS;
}
