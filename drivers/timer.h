/**
 * @file timer.h
 * @brief 1 ms system tick on Timer0 (CTC mode, prescaler 64: 16 MHz / 64 / 250 = 1 kHz).
 */
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void     timer_init(void);
uint32_t timer_millis(void);
/** true once every period_ms; *last keeps the last trigger time (wrap-safe). */
uint8_t  timer_elapsed(uint32_t *last, uint32_t period_ms);

#endif /* TIMER_H */
