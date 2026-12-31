#include <stdint.h>
#include <stdio.h>

enum { ONE = 256 };                             /* the raw value of 1.0 */

static void show(const char *name, int32_t raw)
{
    printf("%-9s raw %5d means %.4f\n", name, (int)raw, (double)raw / ONE);
}

int main(void)
{
    const int32_t a = 384;                      /* 1.5 */
    const int32_t b = 576;                      /* 2.25 */

    show("a", a);
    show("b", b);
    show("a + b", a + b);
    show("a * b ?", a * b);                     /* BROKEN - do not copy */
    show("a * b", a * b / ONE);
    show("a / b ?", a / b);                     /* BROKEN - do not copy */
    show("a / b", a * ONE / b);
    return 0;
}
