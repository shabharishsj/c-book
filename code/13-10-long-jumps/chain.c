#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

struct mark {
    jmp_buf place;
    struct mark *outer;
};

static struct mark *innermost = NULL;

_Noreturn static void fail(const char *message)
{
    struct mark *m = innermost;

    printf("error: %s\n", message);
    if (m == NULL) {
        exit(EXIT_FAILURE);             /* there is no mark */
    }
    innermost = m->outer;               /* this mark is used up */
    longjmp(m->place, 1);
}

static void inner_part(void)
{
    struct mark m = {.outer = innermost};

    innermost = &m;
    if (setjmp(m.place) == 0) {
        fail("in the inner part");
    } else {
        printf("inner part gave up, and passes it on\n");
        fail("once more");
    }
}

int main(void)
{
    struct mark m = {.outer = NULL};

    innermost = &m;
    if (setjmp(m.place) == 0) {
        inner_part();
        innermost = m.outer;
    } else {
        printf("main goes on\n");
    }
    return 0;
}
