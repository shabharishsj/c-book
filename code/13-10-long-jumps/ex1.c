#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;
static int jumps = 0;

int main(void)
{
    switch (setjmp(place)) {
    case 0:
        printf("first\n");
        break;
    case 1:
        printf("value 1\n");
        break;
    default:
        printf("value 2\n");
        break;
    }
    if (jumps < 2) {
        jumps++;
        longjmp(place, jumps);
    }
    printf("%d jumps\n", jumps);
    return 0;
}
