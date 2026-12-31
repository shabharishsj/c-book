#include "check.h"
#include "store.h"

/* What everybody may expect from a store, whatever is behind it. */
int main(void)
{
    int value = -1;

    CHECK_INT(false, store_read(2, &value));        /* nothing there yet */
    CHECK_INT(true, store_write(1, 215));
    CHECK_INT(true, store_read(1, &value));
    CHECK_INT(215, value);
    CHECK_INT(true, store_write(1, -5));            /* write over it */
    CHECK_INT(true, store_read(1, &value));
    CHECK_INT(-5, value);
    CHECK_INT(false, store_write(4, 1));
    CHECK_INT(false, store_read(-1, &value));
    return check_result("contract");
}
