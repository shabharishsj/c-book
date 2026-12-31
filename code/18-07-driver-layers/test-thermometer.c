#include <assert.h>
#include <stdio.h>
#include "fake-bus.h"
#include "thermometer.h"

/* What does the driver make of these two bytes? */
static int tenths_of(uint8_t high, uint8_t low)
{
    struct fake_chip chip = {.address = 0x48, .registers = {high, low}};
    struct bus bus = fake_bus(&chip);
    struct thermometer t = {&bus, 0x48};
    int tenths = 0;

    assert(thermometer_read(&t, &tenths));
    return tenths;
}

static void test_failures(void)
{
    struct fake_chip chip = {.address = 0x48, .registers = {0x15, 0x80}, .fails_at = 2};
    struct bus bus = fake_bus(&chip);
    struct thermometer right = {&bus, 0x48};
    struct thermometer wrong = {&bus, 0x4F};
    int tenths = 999;

    assert(thermometer_read(&right, &tenths) && tenths == 215);
    tenths = 999;
    assert(!thermometer_read(&right, &tenths) && tenths == 999);        /* the 2nd one */
    assert(thermometer_read(&right, &tenths) && tenths == 215);
    assert(!thermometer_read(&wrong, &tenths));
}

int main(void)
{
    assert(tenths_of(0x15, 0x80) == 215);       /* 21.5 */
    assert(tenths_of(0x00, 0x00) == 0);
    assert(tenths_of(0x7F, 0xF0) == 1279);      /* 127.9, the highest */
    assert(tenths_of(0xFF, 0x80) == -5);        /* -0.5 */
    assert(tenths_of(0xD8, 0x00) == -400);      /* -40.0 */
    test_failures();
    printf("all tests passed\n");
    return 0;
}
