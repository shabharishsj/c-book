#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;

int attempt(void (*work)(void))
{
    int plain = 1;
    volatile int safe = 1;

    if (setjmp(place) == 0) {
        plain = 2;
        safe = 2;
        work();
    }
    printf("plain %d, safe %d\n", plain, safe);
    return 0;
}

static void jump(void)
{
    longjmp(place, 1);
}

int main(void)
{
    return attempt(jump);
}
