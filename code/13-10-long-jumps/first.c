#include <setjmp.h>
#include <stdio.h>

static jmp_buf place;

static void inner(void)
{
    printf("inner\n");
    longjmp(place, 42);
}

static void middle(void)
{
    printf("middle\n");
    inner();
    printf("back in middle\n");         /* never printed */
}

static void outer(void)
{
    printf("outer\n");
    middle();
    printf("back in outer\n");          /* never printed */
}

int main(void)
{
    switch (setjmp(place)) {
    case 0:
        printf("place marked\n");
        outer();
        break;
    case 42:
        printf("jumped here\n");
        break;
    default:
        break;
    }
    return 0;
}
