#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "foc_uart_protocol.h"
#include "foc_mit_math.h"

int main(void)
{
    foc_uart_command_t command = {0x56u, 5u, 0.04f, 0.0f, 4.0f, 0.2f, 0.0f, 254u};
    foc_uart_command_t decoded;
    foc_uart_status_t status = {0x56u, 5u, 0u, 0x0102030405060708ULL,
                                1.0f, -2.0f, 0.5f, 254u};
    foc_uart_parser_t parser;
    foc_mit_request_t request;
    uint8_t frame[FOC_UART_MAX_FRAME];
    uint8_t bad[FOC_UART_MAX_FRAME];
    uint8_t length;
    uint8_t i;
    int result = 0;

    assert(foc_uart_crc16((const uint8_t *)"123456789", 9u) == 0x29B1u);
    length = foc_uart_encode_command(&command, frame, sizeof(frame));
    assert(length == 30u);
    assert(frame[0] == 0xA5u && frame[1] == 0x5Au && frame[5] == 22u);
    foc_uart_parser_init(&parser);
    for (i = 0u; i < length; ++i) result = foc_uart_parser_feed(&parser, frame[i], &decoded);
    assert(result == 1);
    assert(decoded.motor_id == command.motor_id && decoded.mode == command.mode);
    assert(decoded.seq == command.seq && decoded.q_ref == command.q_ref);
    assert(decoded.kp == command.kp && decoded.kd == command.kd);

    memcpy(bad, frame, length);
    bad[12] ^= 0x01u;
    foc_uart_parser_init(&parser);
    for (i = 0u; i < length; ++i) result = foc_uart_parser_feed(&parser, bad[i], &decoded);
    assert(result == -1);
    for (i = 0u; i < length; ++i) result = foc_uart_parser_feed(&parser, frame[i], &decoded);
    assert(result == 1);
    foc_uart_parser_init(&parser);
    memcpy(bad, frame, length);
    bad[5] = 255u;
    for (i = 0u; i <= 5u; ++i) result = foc_uart_parser_feed(&parser, bad[i], &decoded);
    assert(result == -1);
    for (i = 0u; i < length; ++i) result = foc_uart_parser_feed(&parser, frame[i], &decoded);
    assert(result == 1);
    foc_uart_parser_init(&parser);
    (void)foc_uart_parser_feed(&parser, 0xA5u, &decoded);
    (void)foc_uart_parser_feed(&parser, 0xA5u, &decoded);
    for (i = 1u; i < length; ++i) result = foc_uart_parser_feed(&parser, frame[i], &decoded);
    assert(result == 1);

    assert(foc_uart_sequence_is_new(254u, 255u));
    assert(foc_uart_sequence_is_new(255u, 0u));
    assert(!foc_uart_sequence_is_new(0u, 0u));
    assert(!foc_uart_sequence_is_new(100u, 99u));
    assert(!foc_uart_command_expired(1099u, 1000u));
    assert(foc_uart_command_expired(1100u, 1000u));
    assert(foc_uart_command_expired(50u, UINT32_MAX - 49u));

    request.q_ref = 0.1f; request.dq_ref = 0.0f;
    request.kp = 10.0f; request.kd = 1.0f; request.iq_ff = 0.0f;
    assert(foc_mit_request_valid(&request));
    assert(foc_mit_iq_command(&request, 0.0f, 0.0f) == 1.0f);
    assert(foc_mit_iq_command(&request, 0.2f, 0.0f) == -1.0f);
    assert(foc_mit_iq_command(&request, NAN, 0.0f) == 0.0f);
    request.q_ref = NAN;
    assert(!foc_mit_request_valid(&request));
    request.q_ref = 0.0f; request.iq_ff = INFINITY;
    assert(!foc_mit_request_valid(&request));
    request.iq_ff = 0.0f; request.kp = 10.1f;
    assert(!foc_mit_request_valid(&request));

    length = foc_uart_encode_status(&status, frame, sizeof(frame));
    assert(length == 31u && frame[3] == FOC_UART_TYPE_STATUS);
    assert(frame[4] == status.seq && frame[5] == FOC_UART_STATUS_LENGTH);
    assert(frame[9] == 0x08u && frame[16] == 0x01u);
    assert(foc_uart_crc16(&frame[2], length - 4u) ==
           ((uint16_t)frame[length - 2u] | ((uint16_t)frame[length - 1u] << 8)));
    return 0;
}
