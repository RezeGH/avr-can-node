#include "can_proto.h"

#include <stddef.h>

#include "board.h"

bool can_encode_sensor(uint8_t node_id, const sensor_msg_t *msg, can_frame_t *frame)
{
    if (msg == NULL || frame == NULL || msg->light_permille > 1000u) {
        return false;
    }
    uint16_t id = (uint16_t)(CAN_ID_SENSOR_BASE + node_id);
    if (id > CAN_STD_ID_MAX) {
        return false;
    }
    frame->id = id;
    frame->dlc = 4u;
    frame->data[0] = (uint8_t)(msg->light_permille >> 8);
    frame->data[1] = (uint8_t)(msg->light_permille & 0xFFu);
    frame->data[2] = msg->sequence;
    frame->data[3] = msg->flags;
    for (uint8_t i = 4u; i < CAN_MAX_DLC; i++) {
        frame->data[i] = 0u;
    }
    return true;
}

bool can_decode_sensor(const can_frame_t *frame, uint8_t *node_id, sensor_msg_t *msg)
{
    if (frame == NULL || msg == NULL || frame->dlc < 4u ||
        frame->id < CAN_ID_SENSOR_BASE || frame->id > CAN_ID_SENSOR_BASE + 0x7Fu) {
        return false;
    }
    uint16_t light = (uint16_t)(((uint16_t)frame->data[0] << 8) | frame->data[1]);
    if (light > 1000u) {
        return false;                       /* implausible value: reject the frame */
    }
    if (node_id != NULL) {
        *node_id = (uint8_t)(frame->id - CAN_ID_SENSOR_BASE);
    }
    msg->light_permille = light;
    msg->sequence = frame->data[2];
    msg->flags = frame->data[3];
    return true;
}

bool can_decode_command(const can_frame_t *frame, uint8_t my_node_id, command_msg_t *cmd)
{
    if (frame == NULL || cmd == NULL || frame->id != CAN_ID_COMMAND || frame->dlc < 2u) {
        return false;
    }
    if (frame->data[0] != my_node_id && frame->data[0] != CMD_TARGET_ALL) {
        return false;                       /* addressed to another node */
    }
    cmd->target = frame->data[0];
    cmd->command = frame->data[1];
    return true;
}

uint8_t can_sequence_gap(uint8_t previous, uint8_t current)
{
    return (uint8_t)(current - previous - 1u);
}

void mcp2515_id_to_regs(uint16_t id, uint8_t *sidh, uint8_t *sidl)
{
    id &= CAN_STD_ID_MAX;
    *sidh = (uint8_t)(id >> 3);
    *sidl = (uint8_t)((id & 0x07u) << 5);  /* EXIDE = 0: standard frame */
}

uint16_t mcp2515_regs_to_id(uint8_t sidh, uint8_t sidl)
{
    return (uint16_t)(((uint16_t)sidh << 3) | (sidl >> 5));
}

uint16_t adc_to_permille(uint16_t adc, uint16_t adc_min, uint16_t adc_max)
{
    if (adc_max <= adc_min || adc <= adc_min) {
        return 0u;
    }
    if (adc >= adc_max) {
        return 1000u;
    }
    return (uint16_t)(((uint32_t)(adc - adc_min) * 1000u) / (uint32_t)(adc_max - adc_min));
}

uint16_t uart_ubrr(uint32_t f_cpu, uint32_t baud, bool u2x)
{
    uint32_t divisor = (u2x ? 8u : 16u) * baud;
    return (uint16_t)(((f_cpu + divisor / 2u) / divisor) - 1u);   /* rounded */
}

int16_t uart_baud_error_permille(uint32_t f_cpu, uint32_t baud, bool u2x)
{
    uint32_t real = f_cpu / ((u2x ? 8u : 16u) * ((uint32_t)uart_ubrr(f_cpu, baud, u2x) + 1u));
    return (int16_t)(((int32_t)real - (int32_t)baud) * 1000 / (int32_t)baud);
}
