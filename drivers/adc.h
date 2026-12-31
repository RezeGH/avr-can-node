/**
 * @file adc.h
 * @brief 10-bit ADC driver, AVcc reference, 125 kHz ADC clock (16 MHz / 128).
 */
#ifndef ADC_H
#define ADC_H

#include <stdbool.h>
#include <stdint.h>

void adc_init(void);
/** Blocking conversion. Returns false on timeout (conversion never completed). */
bool adc_read(uint8_t channel, uint16_t *value);
/** Average of `samples` conversions (1..64). */
bool adc_read_average(uint8_t channel, uint8_t samples, uint16_t *value);

#endif /* ADC_H */
