/**
 * @file can_proto.h
 * @brief Application protocol on the CAN bus, and MCP2515 identifier encoding.
 *
 * Pure logic (no hardware access), unit-tested on the host.
 *
 * Sensor frame, id = CAN_ID_SENSOR_BASE + node id, DLC 4, big-endian:
 *   byte 0-1  light level in per-mille (0..1000)
 *   byte 2    sequence counter (wraps at 255): the receiver detects lost frames
 *   byte 3    status flags (bit0 ADC fault, bit1 CAN errors seen since last frame)
 *
 * Command frame, id = CAN_ID_COMMAND, DLC >= 2:
 *   byte 0    target node id (0xFF = all nodes)
 *   byte 1    command (1 = identify: blink the status LED)
 */
#ifndef CAN_PROTO_H
#define CAN_PROTO_H

#include <stdbool.h>
#include <stdint.h>

#define CAN_MAX_DLC        8u
#define CAN_STD_ID_MAX     0x7FFu

#define SENSOR_FLAG_ADC_FAULT  0x01u
#define SENSOR_FLAG_CAN_ERRORS 0x02u

#define CMD_TARGET_ALL     0xFFu
#define CMD_IDENTIFY       0x01u

typedef struct {
    uint16_t id;              /* 11-bit standard identifier */
    uint8_t  dlc;
    uint8_t  data[CAN_MAX_DLC];
} can_frame_t;

typedef struct {
    uint16_t light_permille;
    uint8_t  sequence;
    uint8_t  flags;
} sensor_msg_t;

typedef struct {
    uint8_t target;
    uint8_t command;
} command_msg_t;

/* --- application messages ------------------------------------------------------------ */
bool can_encode_sensor(uint8_t node_id, const sensor_msg_t *msg, can_frame_t *frame);
bool can_decode_sensor(const can_frame_t *frame, uint8_t *node_id, sensor_msg_t *msg);
bool can_decode_command(const can_frame_t *frame, uint8_t my_node_id, command_msg_t *cmd);

/** Frames lost between two sequence numbers (0 if consecutive). */
uint8_t can_sequence_gap(uint8_t previous, uint8_t current);

/* --- MCP2515 standard identifier registers (SIDH / SIDL) ----------------------------- */
void     mcp2515_id_to_regs(uint16_t id, uint8_t *sidh, uint8_t *sidl);
uint16_t mcp2515_regs_to_id(uint8_t sidh, uint8_t sidl);

/* --- helpers ------------------------------------------------------------------------- */
/** Converts an averaged 10-bit ADC reading to per-mille, clamped to 0..1000. */
uint16_t adc_to_permille(uint16_t adc, uint16_t adc_min, uint16_t adc_max);

/** UBRR value for the AVR USART (u2x = double speed mode). */
uint16_t uart_ubrr(uint32_t f_cpu, uint32_t baud, bool u2x);
/** Baud rate error of that UBRR value, in tenths of a percent (signed). */
int16_t  uart_baud_error_permille(uint32_t f_cpu, uint32_t baud, bool u2x);

#endif /* CAN_PROTO_H */
