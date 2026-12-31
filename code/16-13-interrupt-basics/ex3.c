#include <stdbool.h>
#include <stdio.h>

static volatile bool flag;
static int works;

static void handler(void)
{
    flag = true;
}

static void work(void)
{
    works++;
    if (works == 1) {
        handler();                      /* an interrupt, just now */
    }
    printf("work %d\n", works);
}

static void main_round(void)
{
    if (flag) {
        flag = false;                   /* first delete, then work */
        work();
    }
}

int main(void)
{
    handler();
    main_round();
    main_round();
    main_round();
    return 0;
}
