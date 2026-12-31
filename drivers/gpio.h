/**
 * @file gpio.h
 * @brief Digital I/O driver for the ATmega328P, written directly on the DDRx/PORTx/PINx registers.
 */
#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { GPIO_PORT_B, GPIO_PORT_C, GPIO_PORT_D } gpio_port_t;

typedef struct {
    gpio_port_t port;
    uint8_t     bit;   /* 0..7 */
} gpio_pin_t;

/* Arduino Uno pin names used in this project */
#define PIN_D2   ((gpio_pin_t){GPIO_PORT_D, 2})
#define PIN_D7   ((gpio_pin_t){GPIO_PORT_D, 7})
#define PIN_D10  ((gpio_pin_t){GPIO_PORT_B, 2})
#define PIN_D11  ((gpio_pin_t){GPIO_PORT_B, 3})
#define PIN_D12  ((gpio_pin_t){GPIO_PORT_B, 4})
#define PIN_D13  ((gpio_pin_t){GPIO_PORT_B, 5})

void gpio_set_output(gpio_pin_t pin);
void gpio_set_input(gpio_pin_t pin, bool pull_up);
void gpio_write(gpio_pin_t pin, bool high);
void gpio_toggle(gpio_pin_t pin);
bool gpio_read(gpio_pin_t pin);

#endif /* GPIO_H */
