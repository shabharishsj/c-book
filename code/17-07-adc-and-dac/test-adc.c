#include <assert.h>
#include <stdio.h>
#include "adc.h"

static uint16_t voltages[16];                   /* what is at the pins */
static int beats;
static bool broken;

/* A measurement takes 14 beats: 2 for sampling, 12 for the questions. */
void adc_hardware(struct adc *a)
{
    if (broken || (a->control & ADC_START) == 0) {
        return;
    }
    beats++;
    if (beats == 14) {
        a->data = voltages[a->channel];
        a->state = ADC_FINISHED;
        a->control = ADC_ON;
        beats = 0;
    }
}

int main(void)
{
    struct adc a = {0};
    uint16_t value = 0;

    voltages[3] = 931;
    assert(adc_read(&a, 3, &value) && value == 931);
    a.state = 0;                                /* reading has deleted the flag */
    broken = true;
    assert(!adc_read(&a, 3, &value));
    printf("one value read, one failure noticed\n");
    return 0;
}
