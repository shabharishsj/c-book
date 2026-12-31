#include <stdbool.h>
#include <stdio.h>

static bool driver_enable;
static char data_register;                      /* '\0': empty */
static char shift_register;                     /* '\0': empty */

static bool register_empty(void)                /* TXE */
{
    return data_register == '\0';
}

static bool complete(void)                      /* TC */
{
    return data_register == '\0' && shift_register == '\0';
}

/* One byte time passes. */
static void hardware_step(void)
{
    if (shift_register != '\0') {
        printf("%c", driver_enable ? shift_register : '?');
    }
    shift_register = data_register;
    data_register = '\0';
}

static void answer(const char *text)
{
    driver_enable = true;
    for (; *text != '\0'; text++) {
        data_register = *text;
        while (!register_empty()) {
            hardware_step();
        }
    }
    while (!complete()) {
        hardware_step();
    }
    driver_enable = false;
}

int main(void)
{
    answer("22.5");
    while (!complete()) {
        hardware_step();
    }
    printf("\n%s\n", driver_enable ? "still blocking the wire" : "the wire is free");
    return 0;
}
