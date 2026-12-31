#include "mcp2515.h"

#include <stddef.h>
#include <util/delay.h>

#include "gpio.h"
#include "spi.h"

/* SPI instructions (datasheet DS20001801, table 12-1) */
#define INSTR_RESET       0xC0u
#define INSTR_READ        0x03u
#define INSTR_WRITE       0x02u
#define INSTR_BIT_MODIFY  0x05u
#define INSTR_RTS_TXB0    0x81u

/* Registers */
#define REG_TEC       0x1Cu
#define REG_REC       0x1Du
#define REG_CANSTAT   0x0Eu
#define REG_CANCTRL   0x0Fu
#define REG_CNF3      0x28u
#define REG_CNF2      0x29u
#define REG_CNF1      0x2Au
#define REG_CANINTE   0x2Bu
#define REG_CANINTF   0x2Cu
#define REG_EFLG      0x2Du
#define REG_TXB0CTRL  0x30u
#define REG_TXB0SIDH  0x31u
#define REG_RXB0CTRL  0x60u
#define REG_RXB0SIDH  0x61u
#define REG_RXB1CTRL  0x70u
#define REG_RXB1SIDH  0x71u

#define CANINTF_RX0IF 0x01u
#define CANINTF_RX1IF 0x02u
#define TXB_TXREQ     0x08u
#define MODE_MASK     0xE0u

#define CS_LOW()  gpio_write(PIN_D10, false)
#define CS_HIGH() gpio_write(PIN_D10, true)

static uint8_t s_last_canstat;
static uint8_t s_last_cnf2;

uint8_t mcp2515_last_cnf2(void)
{
    return s_last_cnf2;
}

uint8_t mcp2515_last_canstat(void)
{
    return s_last_canstat;
}

static void reg_write(uint8_t reg, uint8_t value)
{
    CS_LOW();
    spi_transfer(INSTR_WRITE);
    spi_transfer(reg);
    spi_transfer(value);
    CS_HIGH();
}

static uint8_t reg_read(uint8_t reg)
{
    CS_LOW();
    spi_transfer(INSTR_READ);
    spi_transfer(reg);
    uint8_t value = spi_transfer(0x00u);
    CS_HIGH();
    return value;
}

static void reg_modify(uint8_t reg, uint8_t mask, uint8_t value)
{
    CS_LOW();
    spi_transfer(INSTR_BIT_MODIFY);
    spi_transfer(reg);
    spi_transfer(mask);
    spi_transfer(value);
    CS_HIGH();
}

mcp2515_status_t mcp2515_set_mode(mcp2515_mode_t mode)
{
    reg_modify(REG_CANCTRL, MODE_MASK, (uint8_t)mode);
    for (uint8_t i = 0u; i < 100u; i++) {
        if ((reg_read(REG_CANSTAT) & MODE_MASK) == (uint8_t)mode) {
            return MCP2515_OK;
        }
        _delay_us(100);
    }
    return MCP2515_ERR_MODE;
}

mcp2515_status_t mcp2515_init(uint8_t clock_mhz)
{
    spi_init();

    CS_LOW();
    spi_transfer(INSTR_RESET);
    CS_HIGH();
    _delay_ms(2);                                   /* oscillator start-up after reset */

    /* After a reset the controller is always in configuration mode. Anything else
     * (typically 0x00 or 0xFF) means nobody is answering on the SPI bus. */
    s_last_canstat = reg_read(REG_CANSTAT);
    if ((s_last_canstat & MODE_MASK) != MCP2515_MODE_CONFIG) {
        return MCP2515_ERR_NO_DEVICE;
    }

    /* 500 kbit/s, sample point 62.5 % (8 MHz) or 75 % (16 MHz). */
    if (clock_mhz == 16u) {
        reg_write(REG_CNF1, 0x00u);                 /* BRP = 0 -> TQ = 125 ns, 16 TQ per bit */
        reg_write(REG_CNF2, 0xF0u);
        reg_write(REG_CNF3, 0x86u);
    } else {
        reg_write(REG_CNF1, 0x00u);                 /* BRP = 0 -> TQ = 250 ns, 8 TQ per bit */
        reg_write(REG_CNF2, 0x90u);                 /* PRSEG 1 TQ, PHSEG1 3 TQ */
        reg_write(REG_CNF3, 0x02u);                 /* PHSEG2 3 TQ */
    }
    s_last_cnf2 = reg_read(REG_CNF2);
    if (s_last_cnf2 != (clock_mhz == 16u ? 0xF0u : 0x90u)) {
        return MCP2515_ERR_NO_DEVICE;               /* write did not stick: SPI problem */
    }

    reg_write(REG_RXB0CTRL, 0x64u);                 /* accept all frames, rollover to RXB1 */
    reg_write(REG_RXB1CTRL, 0x60u);
    reg_write(REG_CANINTE, CANINTF_RX0IF | CANINTF_RX1IF);  /* INT pin low when a frame arrives */
    reg_write(REG_CANINTF, 0x00u);

    return mcp2515_set_mode(MCP2515_MODE_NORMAL);
}

mcp2515_status_t mcp2515_send(const can_frame_t *frame)
{
    if (frame == NULL || frame->dlc > CAN_MAX_DLC || frame->id > CAN_STD_ID_MAX) {
        return MCP2515_ERR_BAD_FRAME;
    }
    if ((reg_read(REG_TXB0CTRL) & TXB_TXREQ) != 0u) {
        return MCP2515_ERR_TX_BUSY;
    }

    uint8_t sidh;
    uint8_t sidl;
    mcp2515_id_to_regs(frame->id, &sidh, &sidl);

    CS_LOW();                                       /* one sequential write: SIDH .. D7 */
    spi_transfer(INSTR_WRITE);
    spi_transfer(REG_TXB0SIDH);
    spi_transfer(sidh);
    spi_transfer(sidl);
    spi_transfer(0x00u);                            /* EID8 */
    spi_transfer(0x00u);                            /* EID0 */
    spi_transfer(frame->dlc);
    for (uint8_t i = 0u; i < frame->dlc; i++) {
        spi_transfer(frame->data[i]);
    }
    CS_HIGH();

    CS_LOW();
    spi_transfer(INSTR_RTS_TXB0);                   /* request to send */
    CS_HIGH();
    return MCP2515_OK;
}

static void read_rx_buffer(uint8_t sidh_reg, can_frame_t *frame)
{
    CS_LOW();
    spi_transfer(INSTR_READ);
    spi_transfer(sidh_reg);
    uint8_t sidh = spi_transfer(0x00u);
    uint8_t sidl = spi_transfer(0x00u);
    (void)spi_transfer(0x00u);                      /* EID8 */
    (void)spi_transfer(0x00u);                      /* EID0 */
    uint8_t dlc = (uint8_t)(spi_transfer(0x00u) & 0x0Fu);
    if (dlc > CAN_MAX_DLC) {
        dlc = CAN_MAX_DLC;
    }
    for (uint8_t i = 0u; i < dlc; i++) {
        frame->data[i] = spi_transfer(0x00u);
    }
    CS_HIGH();
    frame->id = mcp2515_regs_to_id(sidh, sidl);
    frame->dlc = dlc;
}

bool mcp2515_receive(can_frame_t *frame)
{
    uint8_t flags = reg_read(REG_CANINTF);
    if ((flags & CANINTF_RX0IF) != 0u) {
        read_rx_buffer(REG_RXB0SIDH, frame);
        reg_modify(REG_CANINTF, CANINTF_RX0IF, 0x00u);   /* free the buffer */
        return true;
    }
    if ((flags & CANINTF_RX1IF) != 0u) {
        read_rx_buffer(REG_RXB1SIDH, frame);
        reg_modify(REG_CANINTF, CANINTF_RX1IF, 0x00u);
        return true;
    }
    return false;
}

void mcp2515_read_errors(mcp2515_errors_t *errors)
{
    errors->tec = reg_read(REG_TEC);
    errors->rec = reg_read(REG_REC);
    errors->eflg = reg_read(REG_EFLG);
}

mcp2515_status_t mcp2515_self_test(void)
{
    mcp2515_status_t st = mcp2515_set_mode(MCP2515_MODE_LOOPBACK);
    if (st != MCP2515_OK) {
        return st;
    }

    can_frame_t out = {.id = 0x7A5u, .dlc = 8u, .data = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x23, 0x45, 0x67}};
    can_frame_t in = {0};
    st = mcp2515_send(&out);

    bool received = false;
    for (uint8_t i = 0u; st == MCP2515_OK && i < 50u && !received; i++) {
        _delay_ms(1);
        received = mcp2515_receive(&in);
    }

    if (st == MCP2515_OK) {
        if (!received) {
            st = MCP2515_ERR_TIMEOUT;
        } else if (in.id != out.id || in.dlc != out.dlc) {
            st = MCP2515_ERR_BAD_FRAME;
        } else {
            for (uint8_t i = 0u; i < out.dlc; i++) {
                if (in.data[i] != out.data[i]) {
                    st = MCP2515_ERR_BAD_FRAME;
                }
            }
        }
    }

    mcp2515_status_t back = mcp2515_set_mode(MCP2515_MODE_NORMAL);
    return st != MCP2515_OK ? st : back;
}
