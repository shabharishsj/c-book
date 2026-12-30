#include <stdio.h>
#include <stdlib.h>

static void say_goodbye(void)
{
    printf("goodbye\n");
}

int main(void)
{
    int stock = -3;

    if (atexit(say_goodbye) != 0) {
        return EXIT_FAILURE;
    }
    if (stock < 0) {
        fprintf(stderr, "stock is %d, this cannot be\n", stock);
        abort();
    }
    return EXIT_SUCCESS;
}
