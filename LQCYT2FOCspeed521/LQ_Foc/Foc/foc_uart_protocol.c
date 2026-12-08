#include "foc_uart_protocol.h"
#include <string.h>

typedef char foc_uart_float_must_be_32_bits[(sizeof(float) == 4u) ? 1 : -1];

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static float read_f32_le(const uint8_t *p)
{
    uint32_t bits = read_u32_le(p);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void write_f32_le(uint8_t *p, float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    p[0] = (uint8_t)bits;
    p[1] = (uint8_t)(bits >> 8);
    p[2] = (uint8_t)(bits >> 16);
    p[3] = (uint8_t)(bits >> 24);
}

uint16_t foc_uart_crc16(const uint8_t *data, uint32_t length)
{
    uint16_t crc = 0xFFFFu;
    uint32_t i;
    uint8_t bit;
    for (i = 0u; i < length; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

int foc_uart_sequence_is_new(uint8_t previous, uint8_t next)
{
    uint8_t delta = (uint8_t)(next - previous);
    return delta != 0u && delta <= 127u;
}

int foc_uart_command_expired(uint32_t now_ms, uint32_t last_ms)
{
    return (uint32_t)(now_ms - last_ms) >= FOC_UART_COMMAND_TIMEOUT_MS;
}

void foc_uart_parser_init(foc_uart_parser_t *parser)
{
    memset(parser, 0, sizeof(*parser));
}

static int parser_reject(foc_uart_parser_t *parser, uint8_t byte)
{
    parser->state = (byte == FOC_UART_SOF_0) ? 1u : 0u;
    parser->index = 0u;
    parser->length = 0u;
    return -1;
}

int foc_uart_parser_feed(foc_uart_parser_t *parser, uint8_t byte, foc_uart_command_t *command)
{
    uint16_t actual_crc;
    uint16_t received_crc;
    const uint8_t *p;
    if (parser->state == 0u) {
        if (byte == FOC_UART_SOF_0) parser->state = 1u;
        return 0;
    }
    if (parser->state == 1u) {
        if (byte == FOC_UART_SOF_1) {
            parser->state = 2u;
            parser->index = 0u;
        } else if (byte != FOC_UART_SOF_0) {
            parser->state = 0u;
        }
        return 0;
    }
    parser->frame[parser->index++] = byte;
    if (parser->index == 4u) {
        parser->length = parser->frame[3];
        if (parser->length != FOC_UART_COMMAND_LENGTH ||
            parser->frame[0] != FOC_UART_VERSION ||
            parser->frame[1] != FOC_UART_TYPE_COMMAND) {
            return parser_reject(parser, byte);
        }
    }
    if (parser->index < 4u || parser->index < (uint8_t)(parser->length + 6u)) return 0;

    actual_crc = foc_uart_crc16(parser->frame, (uint32_t)parser->length + 4u);
    received_crc = (uint16_t)parser->frame[parser->length + 4u] |
                   ((uint16_t)parser->frame[parser->length + 5u] << 8);
    if (actual_crc != received_crc) return parser_reject(parser, byte);

    p = &parser->frame[4];
    command->seq = parser->frame[2];
    command->motor_id = p[0];
    command->mode = p[1];
    command->q_ref = read_f32_le(&p[2]);
    command->dq_ref = read_f32_le(&p[6]);
    command->kp = read_f32_le(&p[10]);
    command->kd = read_f32_le(&p[14]);
    command->iq_ff = read_f32_le(&p[18]);
    parser->state = 0u;
    parser->index = 0u;
    return 1;
}

static uint8_t finish_frame(uint8_t *out, uint8_t payload_length)
{
    uint16_t crc = foc_uart_crc16(&out[2], (uint32_t)payload_length + 4u);
    out[payload_length + 6u] = (uint8_t)crc;
    out[payload_length + 7u] = (uint8_t)(crc >> 8);
    return (uint8_t)(payload_length + 8u);
}

uint8_t foc_uart_encode_command(const foc_uart_command_t *command, uint8_t *out, uint8_t capacity)
{
    uint8_t *p;
    if (capacity < FOC_UART_COMMAND_LENGTH + 8u) return 0u;
    out[0] = FOC_UART_SOF_0; out[1] = FOC_UART_SOF_1;
    out[2] = FOC_UART_VERSION; out[3] = FOC_UART_TYPE_COMMAND;
    out[4] = command->seq; out[5] = FOC_UART_COMMAND_LENGTH;
    p = &out[6];
    p[0] = command->motor_id; p[1] = command->mode;
    write_f32_le(&p[2], command->q_ref);
    write_f32_le(&p[6], command->dq_ref);
    write_f32_le(&p[10], command->kp);
    write_f32_le(&p[14], command->kd);
    write_f32_le(&p[18], command->iq_ff);
    return finish_frame(out, FOC_UART_COMMAND_LENGTH);
}

uint8_t foc_uart_encode_status(const foc_uart_status_t *status, uint8_t *out, uint8_t capacity)
{
    uint8_t i;
    uint8_t *p;
    if (capacity < FOC_UART_STATUS_LENGTH + 8u) return 0u;
    out[0] = FOC_UART_SOF_0; out[1] = FOC_UART_SOF_1;
    out[2] = FOC_UART_VERSION; out[3] = FOC_UART_TYPE_STATUS;
    out[4] = status->seq; out[5] = FOC_UART_STATUS_LENGTH;
    p = &out[6];
    p[0] = status->motor_id; p[1] = status->mode; p[2] = status->result;
    for (i = 0u; i < 8u; ++i) p[3u + i] = (uint8_t)(status->fault_code >> (8u * i));
    write_f32_le(&p[11], status->q);
    write_f32_le(&p[15], status->dq);
    write_f32_le(&p[19], status->iq);
    return finish_frame(out, FOC_UART_STATUS_LENGTH);
}
