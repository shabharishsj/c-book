#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;
static int jumps = 0;

int main(void)
{
    if (setjmp(place) == 0) {
        printf("first\n");
    } else {
        printf("again\n");
    }
    if (jumps < 2) {
        jumps++;
        longjmp(place, jumps);
    }
    printf("%d jumps\n", jumps);
    return 0;
}
