#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { CHANNELS = 4, PWM_ON = 1u << 0, LARGEST_PERIOD = 65535 };

struct pwm {
    volatile uint32_t control;          /* bit 0: on */
    volatile uint32_t period;
    volatile uint32_t duty;
    uint32_t reserved;
};

_Static_assert(sizeof(struct pwm) == 0x10, "the channels lie 0x10 apart");

static struct pwm chip[CHANNELS];       /* the hardware, in the simulation */

static bool pwm_set(struct pwm *p, uint32_t period, unsigned int percent)
{
    if (period == 0 || period > LARGEST_PERIOD || percent > 100) {
        return false;
    }
    p->period = period;
    p->duty = period * percent / 100;
    return true;
}

static void pwm_on(struct pwm *p)
{
    p->control |= PWM_ON;
}

static void pwm_off(struct pwm *p)
{
    p->control &= ~(uint32_t)PWM_ON;
}

int main(int argc, char *argv[])
{
    for (int i = 0; i < CHANNELS; i++) {
        pwm_off(&chip[i]);
    }
    for (int i = 1; i < argc; i++) {
        unsigned int channel = 0;
        unsigned int period = 0;
        unsigned int percent = 0;
        char rest = 0;

        if (sscanf(argv[i], "%u:%u:%u%c", &channel, &period, &percent, &rest) != 3
            || channel >= CHANNELS) {
            fprintf(stderr, "Usage: ex4 CHANNEL:PERIOD:PERCENT ...\n");
            return 2;
        }
        if (pwm_set(&chip[channel], period, percent)) {
            pwm_on(&chip[channel]);
        } else {
            printf("refused\n");
        }
    }
    for (int i = 0; i < CHANNELS; i++) {
        printf("%d: %u %u %u\n", i, (unsigned)chip[i].control, (unsigned)chip[i].period,
               (unsigned)chip[i].duty);
    }
    return 0;
}
