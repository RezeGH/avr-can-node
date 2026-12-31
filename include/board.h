/**
 * @file board.h
 * @brief Board configuration: Arduino Uno (ATmega328P, 16 MHz) + MCP2515 CAN module.
 *
 * Wiring (MCP2515 / TJA1050 module, 8 MHz crystal):
 *   VCC -> 5V      GND -> GND
 *   CS  -> D10     SO  -> D12 (MISO)
 *   SI  -> D11     SCK -> D13
 *   INT -> D2
 * Sensors / indicators:
 *   LDR divider -> A0 (5V -> LDR -> A0 -> 10 kOhm -> GND)
 *   Status LED  -> D7 -> 220 Ohm -> GND
 */
#ifndef BOARD_H
#define BOARD_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define UART_BAUD           115200UL

#define NODE_ID             0x01u     /* this node's number on the bus */
#define CAN_ID_SENSOR_BASE  0x120u    /* sensor frame id = base + node id */
#define CAN_ID_COMMAND      0x200u    /* frames sent by the supervisor */

#define SENSOR_PERIOD_MS    100u      /* ADC sampling period */
#define CAN_TX_PERIOD_MS    500u      /* sensor frame period */
#define REPORT_PERIOD_MS    1000u     /* UART status line period */

#define LDR_ADC_CHANNEL     0u
#define ADC_OVERSAMPLING    8u
#define LDR_ADC_DARK        20u       /* calibrate: ADC value with the LDR covered */
#define LDR_ADC_BRIGHT      1000u     /* calibrate: ADC value under a lamp */

#define MCP2515_CLOCK_MHZ   8u        /* crystal fitted on the module */

#endif /* BOARD_H */
