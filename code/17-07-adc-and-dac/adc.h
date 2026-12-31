#ifndef ADC_H
#define ADC_H

#include <stdbool.h>
#include <stdint.h>

struct adc {
    volatile uint32_t control;          /* bit 0: on, bit 1: start (goes back to 0) */
    volatile uint32_t channel;          /* 0 to 15 */
    volatile uint32_t state;            /* bit 0: finished; reading DATA deletes it */
    volatile uint32_t data;
};

enum { ADC_ON = 1u << 0, ADC_START = 1u << 1, ADC_FINISHED = 1u << 0 };

/* false if the ADC does not answer in time. */
bool adc_read(struct adc *a, unsigned int channel, uint16_t *value);

/* What the hardware does meanwhile. On the chip, this function is empty. */
void adc_hardware(struct adc *a);

#endif
