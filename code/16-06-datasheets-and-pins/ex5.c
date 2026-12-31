#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FUNCTIONS = 3 };

static const struct {
    const char *name;
    const char *functions[FUNCTIONS];
} pins[] = {
    {"PA0", {"TIM2_1", "UART2_CTS", "ADC0"}},
    {"PA2", {"TIM2_3", "UART2_TX", "ADC2"}},
    {"PA3", {"TIM2_4", "UART2_RX", "ADC3"}},
    {"PA5", {"SPI1_CLK", "TIM2_1", "ADC5"}},
    {"PA9", {"TIM1_2", "UART1_TX", "I2C1_CLK"}}
};

enum { PINS = sizeof pins / sizeof pins[0] };

static bool can_do(int pin, const char *function)
{
    for (int i = 0; i < FUNCTIONS; i++) {
        if (strcmp(pins[pin].functions[i], function) == 0) {
            return true;
        }
    }
    return false;
}

/* used: one bit per pin. chosen[i] gets the pin for wanted[i]. */
static bool solve(char *wanted[], int count, unsigned int used, int chosen[])
{
    if (count == 0) {
        return true;
    }
    for (int pin = 0; pin < PINS; pin++) {
        if ((used >> pin & 1u) != 0 || !can_do(pin, wanted[0])) {
            continue;
        }
        chosen[0] = pin;
        if (solve(wanted + 1, count - 1, used | 1u << pin, chosen + 1)) {
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    int chosen[PINS] = {0};
    int count = argc - 1;

    if (count < 1) {
        fprintf(stderr, "Usage: ex5 FUNCTION...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        bool known = false;

        for (int pin = 0; pin < PINS; pin++) {
            known = known || can_do(pin, argv[i]);
        }
        if (!known) {
            fprintf(stderr, "unknown: %s\n", argv[i]);
            return 2;
        }
    }
    if (count > PINS || !solve(argv + 1, count, 0, chosen)) {
        printf("no solution\n");
        return 1;
    }
    for (int i = 0; i < count; i++) {
        printf("%s -> %s\n", argv[i + 1], pins[chosen[i]].name);
    }
    return 0;
}
