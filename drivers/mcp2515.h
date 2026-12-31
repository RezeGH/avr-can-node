/**
 * @file mcp2515.h
 * @brief Driver for the Microchip MCP2515 stand-alone CAN controller, over SPI.
 *
 * Standard 11-bit frames, 500 kbit/s. Transmit buffer 0 only; receive buffer 0 with
 * rollover into buffer 1, all frames accepted (filtering is done in software).
 */
#ifndef MCP2515_H
#define MCP2515_H

#include <stdbool.h>
#include <stdint.h>

#include "can_proto.h"

typedef enum {
    MCP2515_MODE_NORMAL   = 0x00,
    MCP2515_MODE_SLEEP    = 0x20,
    MCP2515_MODE_LOOPBACK = 0x40,   /* frames are looped back internally, nothing on the bus */
    MCP2515_MODE_LISTEN   = 0x60,
    MCP2515_MODE_CONFIG   = 0x80,
} mcp2515_mode_t;

typedef enum {
    MCP2515_OK = 0,
    MCP2515_ERR_NO_DEVICE,      /* no answer on SPI: module missing or miswired */
    MCP2515_ERR_MODE,           /* the controller refused the mode change */
    MCP2515_ERR_TX_BUSY,        /* previous frame still pending (no ACK on the bus?) */
    MCP2515_ERR_BAD_FRAME,
    MCP2515_ERR_TIMEOUT,
} mcp2515_status_t;

typedef struct {
    uint8_t tec;        /* transmit error counter */
    uint8_t rec;        /* receive error counter */
    uint8_t eflg;       /* error flags register */
} mcp2515_errors_t;

mcp2515_status_t mcp2515_init(uint8_t clock_mhz);
/** Raw CANSTAT value read after the last reset: 0x80 expected, 0xFF = MISO not connected, 0x00 = SCK/CS/MOSI problem. */
uint8_t          mcp2515_last_canstat(void);
/** CNF2 value read back after configuration (0x90 expected with an 8 MHz crystal). */
uint8_t          mcp2515_last_cnf2(void);
mcp2515_status_t mcp2515_set_mode(mcp2515_mode_t mode);
mcp2515_status_t mcp2515_send(const can_frame_t *frame);
/** Non-blocking: false if no frame is waiting. */
bool             mcp2515_receive(can_frame_t *frame);
void             mcp2515_read_errors(mcp2515_errors_t *errors);
/** Sends one frame in loopback mode and checks it comes back unchanged. */
mcp2515_status_t mcp2515_self_test(void);

#endif /* MCP2515_H */
