#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

static volatile uint32_t s_millis;

ISR(TIMER0_COMPA_vect)
{
    s_millis++;
}

void timer_init(void)
{
    TCCR0A = (1u << WGM01);                 /* CTC, TOP = OCR0A */
    OCR0A  = 249u;                          /* 250 counts */
    TIMSK0 = (1u << OCIE0A);
    TCCR0B = (1u << CS01) | (1u << CS00);   /* prescaler 64: starts the timer */
}

uint32_t timer_millis(void)
{
    uint32_t now;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {     /* 32-bit read is 4 instructions on AVR */
        now = s_millis;
    }
    return now;
}

uint8_t timer_elapsed(uint32_t *last, uint32_t period_ms)
{
    uint32_t now = timer_millis();
    if ((uint32_t)(now - *last) >= period_ms) {
        *last += period_ms;                 /* fixed rate, no drift */
        if ((uint32_t)(now - *last) >= period_ms) {
            *last = now;                    /* we fell far behind: resynchronize */
        }
        return 1u;
    }
    return 0u;
}
