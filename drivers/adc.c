#include "adc.h"

#include <avr/io.h>

#define ADC_TIMEOUT_LOOPS 2000u   /* a conversion takes ~104 us; this is several ms */

void adc_init(void)
{
    ADMUX  = (1u << REFS0);                                  /* AVcc reference, right adjusted */
    ADCSRA = (1u << ADEN) | (1u << ADPS2) | (1u << ADPS1) | (1u << ADPS0);  /* /128 */
    DIDR0  = 0x3Fu;                                          /* disable digital buffers on A0..A5 */
}

bool adc_read(uint8_t channel, uint16_t *value)
{
    ADMUX = (uint8_t)((ADMUX & 0xF0u) | (channel & 0x0Fu));
    ADCSRA |= (1u << ADSC);
    uint16_t loops = 0u;
    while ((ADCSRA & (1u << ADSC)) != 0u) {
        if (++loops > ADC_TIMEOUT_LOOPS) {
            return false;
        }
    }
    *value = ADC;                                            /* reads ADCL then ADCH */
    return true;
}

bool adc_read_average(uint8_t channel, uint8_t samples, uint16_t *value)
{
    if (samples == 0u || samples > 64u) {
        return false;
    }
    uint32_t sum = 0u;
    uint16_t sample;
    (void)adc_read(channel, &sample);                        /* discard: first after a mux change */
    for (uint8_t i = 0u; i < samples; i++) {
        if (!adc_read(channel, &sample)) {
            return false;
        }
        sum += sample;
    }
    *value = (uint16_t)(sum / samples);
    return true;
}
