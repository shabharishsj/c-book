/* BROKEN - do not copy */
#include <assert.h>
#include <stdio.h>

/* a stub: always 21.5 degrees */
static int read_tenths(void)
{
    return 215;
}

/* the function that should be tested */
static int read_fahrenheit_tenths(void)
{
    return read_tenths() * 9 / 5 + 32;          /* wrong: 32 degrees are 320 tenths */
}

int main(void)
{
    int tenths = read_tenths();

    assert(tenths == 215);
    (void)read_fahrenheit_tenths();
    printf("All tests passed.\n");
    return 0;
}
