#include "adc.h"

enum { PATIENCE = 1000 };

bool adc_read(struct adc *a, unsigned int channel, uint16_t *value)
{
    a->channel = channel;
    a->control = ADC_ON | ADC_START;
    for (int i = 0; i < PATIENCE; i++) {
        adc_hardware(a);
        if (a->state & ADC_FINISHED) {
            *value = (uint16_t)a->data;
            return true;
        }
    }
    return false;                               /* no clock? broken? */
}
