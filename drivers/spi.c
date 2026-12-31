#include "spi.h"

#include <avr/io.h>

#include "gpio.h"

void spi_init(void)
{
    gpio_set_output(PIN_D13);           /* SCK  */
    gpio_set_output(PIN_D11);           /* MOSI */
    gpio_set_input(PIN_D12, false);     /* MISO */
    gpio_set_output(PIN_D10);           /* SS: must be an output, or the SPI drops to slave mode */
    gpio_write(PIN_D10, true);
    SPCR = (1u << SPE) | (1u << MSTR) | (1u << SPR0);  /* master, mode 0, F_CPU/16 = 1 MHz:
                                                     * robust with long breadboard wires */
    SPSR = 0u;
}

uint8_t spi_transfer(uint8_t out)
{
    SPDR = out;
    while ((SPSR & (1u << SPIF)) == 0u) {
        /* 8 bits at 4 MHz: 2 us */
    }
    return SPDR;
}
