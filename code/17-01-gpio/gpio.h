#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stdint.h>

/* The registers of a port. */
struct gpio {
    volatile uint32_t mode;             /* 2 bits per pin */
    volatile uint32_t pull;             /* 2 bits per pin */
    volatile uint32_t in;
    volatile uint32_t out;
    volatile uint32_t set;              /* write 1: OUT becomes 1 */
    volatile uint32_t clear;            /* write 1: OUT becomes 0 */
};

enum gpio_pull { PULL_NONE = 0, PULL_UP = 1, PULL_DOWN = 2 };

/* The pin becomes an output, and shows this level from the first moment. */
void gpio_output(struct gpio *port, unsigned int pin, bool level);

void gpio_input(struct gpio *port, unsigned int pin, enum gpio_pull pull);

void gpio_write(struct gpio *port, unsigned int pin, bool level);
bool gpio_read(struct gpio *port, unsigned int pin);

#endif
