/**
 * @file main.c
 * @brief CAN sensor node: samples a light sensor, publishes it on the CAN bus, obeys commands.
 *
 * Super-loop with fixed-rate jobs driven by the 1 ms tick (no RTOS on purpose: this node
 * shows bare-metal C on the registers). If the CAN controller is missing at boot, the node
 * keeps running in degraded mode and reports over the serial port only.
 */
#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <stdbool.h>

#include "adc.h"
#include "board.h"
#include "can_proto.h"
#include "gpio.h"
#include "mcp2515.h"
#include "timer.h"
#include "uart.h"

#define LED PIN_D7

typedef struct {
    uint16_t light_permille;
    uint8_t  sequence;
    uint8_t  flags;
    bool     can_ok;
    uint32_t frames_sent;
    uint32_t frames_received;
    uint32_t tx_busy;
    uint16_t identify_ms_left;
} node_state_t;

static node_state_t s_node;

static const char *status_text(mcp2515_status_t st)
{
    switch (st) {
    case MCP2515_OK:            return "OK";
    case MCP2515_ERR_NO_DEVICE: return "no device (check wiring)";
    case MCP2515_ERR_MODE:      return "mode change refused";
    case MCP2515_ERR_TX_BUSY:   return "TX busy";
    case MCP2515_ERR_BAD_FRAME: return "frame mismatch";
    default:                    return "timeout";
    }
}

static void can_start(void)
{
    mcp2515_status_t st = mcp2515_init(MCP2515_CLOCK_MHZ);
    uart_puts("MCP2515 init: ");
    uart_puts(status_text(st));
    uart_puts(" (CANSTAT=0x");
    uart_put_hex8(mcp2515_last_canstat());
    uart_puts(", CNF2=0x");
    uart_put_hex8(mcp2515_last_cnf2());
    uart_puts(")\n");
    if (st == MCP2515_OK) {
        st = mcp2515_self_test();
        uart_puts("MCP2515 loopback self-test: ");
        uart_puts(status_text(st));
        uart_puts("\n");
    }
    s_node.can_ok = (st == MCP2515_OK);
    if (!s_node.can_ok) {
        uart_puts("Degraded mode: serial reporting only\n");
    }
}

static void sample_sensor(void)
{
    uint16_t raw;
    if (adc_read_average(LDR_ADC_CHANNEL, ADC_OVERSAMPLING, &raw)) {
        s_node.light_permille = adc_to_permille(raw, LDR_ADC_DARK, LDR_ADC_BRIGHT);
        s_node.flags &= (uint8_t)~SENSOR_FLAG_ADC_FAULT;
    } else {
        s_node.flags |= SENSOR_FLAG_ADC_FAULT;
    }
}

static void publish(void)
{
    if (!s_node.can_ok) {
        return;
    }
    mcp2515_errors_t err;
    mcp2515_read_errors(&err);
    if (err.tec != 0u || err.rec != 0u) {
        s_node.flags |= SENSOR_FLAG_CAN_ERRORS;
    }

    sensor_msg_t msg = {
        .light_permille = s_node.light_permille,
        .sequence = s_node.sequence,
        .flags = s_node.flags,
    };
    can_frame_t frame;
    if (!can_encode_sensor(NODE_ID, &msg, &frame)) {
        return;
    }
    mcp2515_status_t st = mcp2515_send(&frame);
    if (st == MCP2515_OK) {
        s_node.frames_sent++;
        s_node.sequence++;
        s_node.flags &= (uint8_t)~SENSOR_FLAG_CAN_ERRORS;
    } else if (st == MCP2515_ERR_TX_BUSY) {
        s_node.tx_busy++;   /* usually: no other node on the bus to acknowledge the frame */
    }
}

static void poll_bus(void)
{
    if (!s_node.can_ok) {
        return;
    }
    can_frame_t frame;
    while (mcp2515_receive(&frame)) {
        s_node.frames_received++;
        command_msg_t cmd;
        if (can_decode_command(&frame, NODE_ID, &cmd) && cmd.command == CMD_IDENTIFY) {
            s_node.identify_ms_left = 3000u;
            uart_puts("Command: identify\n");
        }
    }
}

static void report(void)
{
    mcp2515_errors_t err = {0};
    if (s_node.can_ok) {
        mcp2515_read_errors(&err);
    }
    uart_puts("light=");
    uart_put_permille(s_node.light_permille);
    uart_puts("% seq=");
    uart_put_u32(s_node.sequence);
    uart_puts(" tx=");
    uart_put_u32(s_node.frames_sent);
    uart_puts(" rx=");
    uart_put_u32(s_node.frames_received);
    uart_puts(" busy=");
    uart_put_u32(s_node.tx_busy);
    uart_puts(" TEC=");
    uart_put_u32(err.tec);
    uart_puts(" REC=");
    uart_put_u32(err.rec);
    uart_puts(" EFLG=0x");
    uart_put_hex8(err.eflg);
    uart_puts(s_node.can_ok ? "\n" : " (no CAN)\n");
}

int main(void)
{
    wdt_disable();
    gpio_set_output(LED);
    gpio_set_input(PIN_D2, true);   /* MCP2515 INT (active low, open drain) */
    uart_init(UART_BAUD);
    adc_init();
    timer_init();
    sei();

    uart_puts("\nAVR CAN sensor node, id 0x");
    uart_put_hex8(NODE_ID);
    uart_puts("\n");
    can_start();

    wdt_enable(WDTO_250MS);         /* a hung loop resets the node */

    uint32_t t_sample = 0u;
    uint32_t t_tx = 0u;
    uint32_t t_report = 0u;
    uint32_t t_led = 0u;

    for (;;) {
        wdt_reset();

        if (timer_elapsed(&t_sample, SENSOR_PERIOD_MS)) {
            sample_sensor();
        }
        if (timer_elapsed(&t_tx, CAN_TX_PERIOD_MS)) {
            publish();
        }
        if (!gpio_read(PIN_D2)) {   /* a frame is waiting */
            poll_bus();
        }
        if (timer_elapsed(&t_report, REPORT_PERIOD_MS)) {
            report();
        }
        if (timer_elapsed(&t_led, 100u)) {
            if (s_node.identify_ms_left > 0u) {
                gpio_toggle(LED);   /* identify: fast blink for 3 s */
                s_node.identify_ms_left = (s_node.identify_ms_left > 100u)
                                              ? (uint16_t)(s_node.identify_ms_left - 100u) : 0u;
            } else {
                /* heartbeat: on 100 ms every second when CAN is up, steady on in degraded mode */
                gpio_write(LED, s_node.can_ok ? ((timer_millis() / 100u) % 10u == 0u) : true);
            }
        }
    }
}
