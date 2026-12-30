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

static void new_line(void)
{
    printf("\n");
}

static void work(void)
{
    printf("C");
}

int main(void)
{
    if (atexit(new_line) != 0 || atexit(b) != 0 || atexit(a) != 0) {
        return EXIT_FAILURE;
    }
    work();
    printf("D");
    return EXIT_SUCCESS;
}
