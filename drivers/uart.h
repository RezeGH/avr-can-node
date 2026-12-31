/**
 * @file uart.h
 * @brief USART0 driver: interrupt-driven receive into a ring buffer, blocking transmit.
 */
#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stdint.h>

void uart_init(uint32_t baud);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_u32(uint32_t value);
void uart_put_hex8(uint8_t value);
/** Prints a per-mille value as a percentage with one decimal ("57.3"). */
void uart_put_permille(uint16_t value);
bool uart_getc(char *c);
uint8_t uart_rx_dropped(void);

#endif /* UART_H */
