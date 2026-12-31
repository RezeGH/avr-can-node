/**
 * Host unit tests for the hardware-independent code (ring buffer, CAN protocol, helpers).
 * Build and run: make test
 */
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "can_proto.h"
#include "ring_buffer.h"

static int s_checks;
static int s_failures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        s_checks++;                                                          \
        if (!(cond)) {                                                       \
            s_failures++;                                                    \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
        }                                                                    \
    } while (0)

static void test_ring_buffer(void)
{
    uint8_t storage[8];
    ring_buffer_t rb;
    uint8_t byte = 0;

    CHECK(!ring_init(&rb, storage, 6));            /* not a power of two */
    CHECK(!ring_init(&rb, storage, 0));
    CHECK(ring_init(&rb, storage, 8));
    CHECK(ring_is_empty(&rb));
    CHECK(!ring_get(&rb, &byte));

    for (uint8_t i = 0; i < 8; i++) {
        CHECK(ring_put(&rb, (uint8_t)(i + 1)));
    }
    CHECK(ring_count(&rb) == 8);
    CHECK(!ring_put(&rb, 99));                     /* full */
    CHECK(rb.dropped == 1);

    for (uint8_t i = 0; i < 8; i++) {
        CHECK(ring_get(&rb, &byte) && byte == i + 1);   /* FIFO order */
    }
    CHECK(ring_is_empty(&rb));

    /* indices wrap past 255 without losing count */
    for (int round = 0; round < 300; round++) {
        CHECK(ring_put(&rb, (uint8_t)round));
        CHECK(ring_get(&rb, &byte) && byte == (uint8_t)round);
    }
    CHECK(ring_count(&rb) == 0);
}

static void test_sensor_frame_roundtrip(void)
{
    sensor_msg_t in = {.light_permille = 573, .sequence = 42, .flags = SENSOR_FLAG_CAN_ERRORS};
    can_frame_t frame;
    CHECK(can_encode_sensor(NODE_ID, &in, &frame));
    CHECK(frame.id == CAN_ID_SENSOR_BASE + NODE_ID);
    CHECK(frame.dlc == 4);
    CHECK(frame.data[0] == 0x02 && frame.data[1] == 0x3D);   /* 573 big-endian */

    sensor_msg_t out;
    uint8_t node = 0;
    CHECK(can_decode_sensor(&frame, &node, &out));
    CHECK(node == NODE_ID);
    CHECK(out.light_permille == 573 && out.sequence == 42 && out.flags == SENSOR_FLAG_CAN_ERRORS);

    sensor_msg_t bad = {.light_permille = 1001};
    CHECK(!can_encode_sensor(NODE_ID, &bad, &frame));        /* out of range */
    CHECK(!can_encode_sensor(0xFF, &in, &frame) || frame.id <= CAN_STD_ID_MAX);
}

static void test_sensor_frame_rejects(void)
{
    can_frame_t frame = {.id = CAN_ID_SENSOR_BASE + 1, .dlc = 3};
    sensor_msg_t msg;
    CHECK(!can_decode_sensor(&frame, NULL, &msg));           /* too short */
    frame.dlc = 4;
    frame.data[0] = 0x03;
    frame.data[1] = 0xE9;                                    /* 1001 */
    CHECK(!can_decode_sensor(&frame, NULL, &msg));           /* implausible */
    frame.id = 0x100;
    frame.data[0] = 0;
    CHECK(!can_decode_sensor(&frame, NULL, &msg));           /* not a sensor id */
    frame.id = CAN_ID_COMMAND;
    CHECK(!can_decode_sensor(&frame, NULL, &msg));           /* the command id is not a sensor id */
}

static void test_commands(void)
{
    command_msg_t cmd;
    can_frame_t frame = {.id = CAN_ID_COMMAND, .dlc = 2, .data = {NODE_ID, CMD_IDENTIFY}};
    CHECK(can_decode_command(&frame, NODE_ID, &cmd) && cmd.command == CMD_IDENTIFY);
    frame.data[0] = CMD_TARGET_ALL;
    CHECK(can_decode_command(&frame, NODE_ID, &cmd));        /* broadcast */
    frame.data[0] = (uint8_t)(NODE_ID + 1);
    CHECK(!can_decode_command(&frame, NODE_ID, &cmd));       /* other node */
    frame.data[0] = NODE_ID;
    frame.dlc = 1;
    CHECK(!can_decode_command(&frame, NODE_ID, &cmd));       /* too short */
}

static void test_sequence_gap(void)
{
    CHECK(can_sequence_gap(10, 11) == 0);
    CHECK(can_sequence_gap(10, 13) == 2);
    CHECK(can_sequence_gap(255, 0) == 0);                    /* wrap */
    CHECK(can_sequence_gap(254, 1) == 2);
}

static void test_mcp2515_id_encoding(void)
{
    uint8_t sidh;
    uint8_t sidl;
    mcp2515_id_to_regs(0x7A5, &sidh, &sidl);
    CHECK(sidh == 0xF4 && sidl == 0xA0);                     /* datasheet layout SID10..SID3 / SID2..SID0 */
    CHECK(mcp2515_regs_to_id(sidh, sidl) == 0x7A5);
    for (uint16_t id = 0; id <= CAN_STD_ID_MAX; id++) {
        mcp2515_id_to_regs(id, &sidh, &sidl);
        CHECK(mcp2515_regs_to_id(sidh, sidl) == id);
        CHECK((sidl & 0x08) == 0);                           /* EXIDE clear: standard frame */
    }
}

static void test_adc_scaling(void)
{
    CHECK(adc_to_permille(0, 20, 1000) == 0);
    CHECK(adc_to_permille(20, 20, 1000) == 0);
    CHECK(adc_to_permille(510, 20, 1000) == 500);
    CHECK(adc_to_permille(1000, 20, 1000) == 1000);
    CHECK(adc_to_permille(1023, 20, 1000) == 1000);
    CHECK(adc_to_permille(500, 600, 100) == 0);              /* bad calibration */
}

static void test_uart_baud(void)
{
    CHECK(uart_ubrr(16000000UL, 115200UL, true) == 16);
    CHECK(uart_ubrr(16000000UL, 9600UL, false) == 103);
    int16_t err_u2x = uart_baud_error_permille(16000000UL, 115200UL, true);
    int16_t err_std = uart_baud_error_permille(16000000UL, 115200UL, false);
    CHECK(err_u2x >= 20 && err_u2x <= 22);                   /* +2.1 % */
    CHECK(err_std <= -34 && err_std >= -36);                 /* -3.5 %: why U2X is used */
}

int main(void)
{
    test_ring_buffer();
    test_sensor_frame_roundtrip();
    test_sensor_frame_rejects();
    test_commands();
    test_sequence_gap();
    test_mcp2515_id_encoding();
    test_adc_scaling();
    test_uart_baud();
    printf("%d checks, %d failures\n", s_checks, s_failures);
    return s_failures == 0 ? 0 : 1;
}
