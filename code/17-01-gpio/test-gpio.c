#include <assert.h>
#include <stdio.h>
#include "fake.h"
#include "gpio.h"
#include "reg.h"

static void start(void)
{
    fake_reset();
    reg_write(&fake_clock, 1);
}

static void test_output(void)
{
    start();
    gpio_output(&fake_port, 5, true);
    assert(fake_level(5) == 'H');
    gpio_write(&fake_port, 5, false);
    assert(fake_level(5) == 'L');
    assert(fake_port.mode == 0xFFFFF7FF);       /* only the field of pin 5 */
}

/* An output that begins high must never have been low. */
static void test_no_jerk(void)
{
    start();
    gpio_output(&fake_port, 3, true);
    assert(fake_was(3, 'H') && !fake_was(3, 'L'));
}

static void test_input(void)
{
    start();
    gpio_input(&fake_port, 0, PULL_UP);
    assert(gpio_read(&fake_port, 0));           /* nothing pressed: pulled up */
    fake_connect(0, LOW);
    assert(!gpio_read(&fake_port, 0));
}

static void test_without_clock(void)
{
    fake_reset();
    gpio_output(&fake_port, 5, true);
    assert(fake_level(5) == '?');               /* nothing has happened */
}

int main(void)
{
    test_output();
    test_no_jerk();
    test_input();
    test_without_clock();
    printf("the driver is all right\n");
    return 0;
}
