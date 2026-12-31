#include "uart.h"

#include <avr/interrupt.h>
#include <avr/io.h>

#include "board.h"
#include "can_proto.h"
#include "ring_buffer.h"

static uint8_t       s_rx_storage[32];
static ring_buffer_t s_rx;

ISR(USART_RX_vect)
{
    uint8_t byte = UDR0;                    /* reading UDR0 clears the interrupt flag */
    (void)ring_put(&s_rx, byte);
}

void uart_init(uint32_t baud)
{
    (void)ring_init(&s_rx, s_rx_storage, sizeof s_rx_storage);
    uint16_t ubrr = uart_ubrr(F_CPU, baud, true);   /* U2X: 2.1 % error at 115200 instead of 3.5 % */
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;
    UCSR0A = (1u << U2X0);
    UCSR0C = (1u << UCSZ01) | (1u << UCSZ00);       /* 8N1 */
    UCSR0B = (1u << RXEN0) | (1u << TXEN0) | (1u << RXCIE0);
}

void uart_putc(char c)
{
    while ((UCSR0A & (1u << UDRE0)) == 0u) {
        /* wait for the data register to be empty */
    }
    UDR0 = (uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

void uart_put_u32(uint32_t value)
{
    char buf[11];
    uint8_t i = 0u;
    do {
        buf[i++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u);
    while (i > 0u) {
        uart_putc(buf[--i]);
    }
}

void uart_put_hex8(uint8_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    uart_putc(digits[value >> 4]);
    uart_putc(digits[value & 0x0Fu]);
}

void uart_put_permille(uint16_t value)
{
    uart_put_u32(value / 10u);
    uart_putc('.');
    uart_putc((char)('0' + (value % 10u)));
}

bool uart_getc(char *c)
{
    uint8_t byte;
    if (!ring_get(&s_rx, &byte)) {
        return false;
    }
    *c = (char)byte;
    return true;
}

uint8_t uart_rx_dropped(void)
{
    return s_rx.dropped;
}
