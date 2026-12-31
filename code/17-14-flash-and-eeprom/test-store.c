#include <assert.h>
#include <stdio.h>
#include "fake-flash.h"
#include "store.h"

/* false: there were fewer actions, so the power did not fail at all. */
static bool test_power_failure(int after)
{
    uint32_t value = 0;
    uint32_t i = 1;

    fake_new_chip();
    fake_fail_after(after);
    for (; i <= 50 && !fake_power_is_off(); i++) {
        store_save(i * 100);
    }
    if (!fake_power_is_off()) {
        return false;
    }
    i--;                                        /* during this one, it failed */
    fake_restart();
    if (store_load(&value)) {
        assert(value == i * 100 || value == (i - 1) * 100);
    } else {
        assert(i == 1);                         /* there was nothing before */
    }
    store_save(7777);
    assert(store_load(&value) && value == 7777);
    return true;
}

int main(void)
{
    int failures = 0;

    while (test_power_failure(failures)) {
        failures++;                             /* the next time, one action later */
    }
    printf("%d power failures survived\n", failures);

    fake_new_chip();
    for (uint32_t i = 0; i < 1000; i++) {
        store_save(i);
    }
    printf("1000 saves, erased %d and %d times\n", fake_erases[0], fake_erases[1]);
    return 0;
}
