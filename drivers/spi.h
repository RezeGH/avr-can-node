/**
 * @file spi.h
 * @brief SPI master driver (mode 0, MSB first, 1 MHz). Chip select is handled by the caller.
 */
#ifndef SPI_H
#define SPI_H

#include <stdint.h>

void    spi_init(void);
uint8_t spi_transfer(uint8_t out);

#endif /* SPI_H */
