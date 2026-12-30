#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;

static int prepare(void)
{
    return setjmp(place);               /* the mark is in here ... */
}

int main(void)
{
    if (prepare() == 0) {               /* ... but prepare has already ended */
        printf("prepared\n");
        longjmp(place, 1);
    }
    printf("landed\n");
    return 0;
}
