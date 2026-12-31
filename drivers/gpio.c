#include "gpio.h"

#include <avr/io.h>

/* The three registers of a port are laid out as PINx, DDRx, PORTx at consecutive addresses. */
static volatile uint8_t *pin_reg(gpio_port_t port)
{
    switch (port) {
    case GPIO_PORT_B: return &PINB;
    case GPIO_PORT_C: return &PINC;
    default:          return &PIND;
    }
}
#define DDR_OF(p)  (pin_reg(p) + 1)
#define PORT_OF(p) (pin_reg(p) + 2)

void gpio_set_output(gpio_pin_t pin)
{
    *DDR_OF(pin.port) |= (uint8_t)(1u << pin.bit);
}

void gpio_set_input(gpio_pin_t pin, bool pull_up)
{
    *DDR_OF(pin.port) &= (uint8_t)~(1u << pin.bit);
    if (pull_up) {
        *PORT_OF(pin.port) |= (uint8_t)(1u << pin.bit);
    } else {
        *PORT_OF(pin.port) &= (uint8_t)~(1u << pin.bit);
    }
}

void gpio_write(gpio_pin_t pin, bool high)
{
    if (high) {
        *PORT_OF(pin.port) |= (uint8_t)(1u << pin.bit);
    } else {
        *PORT_OF(pin.port) &= (uint8_t)~(1u << pin.bit);
    }
}

void gpio_toggle(gpio_pin_t pin)
{
    /* Writing 1 to PINx toggles PORTx in one instruction: no read-modify-write race. */
    *pin_reg(pin.port) = (uint8_t)(1u << pin.bit);
}

bool gpio_read(gpio_pin_t pin)
{
    return (*pin_reg(pin.port) & (uint8_t)(1u << pin.bit)) != 0u;
}
