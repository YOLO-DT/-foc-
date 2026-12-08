#ifndef FOC_UART_PROTOCOL_H
#define FOC_UART_PROTOCOL_H

#include <stdint.h>

#define FOC_UART_SOF_0 0xA5u
#define FOC_UART_SOF_1 0x5Au
#define FOC_UART_VERSION 1u
#define FOC_UART_TYPE_COMMAND 0x01u
#define FOC_UART_TYPE_STATUS 0x81u
#define FOC_UART_COMMAND_LENGTH 22u
#define FOC_UART_STATUS_LENGTH 23u
#define FOC_UART_MAX_PAYLOAD 32u
#define FOC_UART_MAX_FRAME (FOC_UART_MAX_PAYLOAD + 8u)
#define FOC_UART_COMMAND_TIMEOUT_MS 100u

typedef struct {
    uint8_t motor_id;
    uint8_t mode;
    float q_ref;
    float dq_ref;
    float kp;
    float kd;
    float iq_ff;
    uint8_t seq;
} foc_uart_command_t;

typedef struct {
    uint8_t motor_id;
    uint8_t mode;
    uint8_t result;
    uint64_t fault_code;
    float q;
    float dq;
    float iq;
    uint8_t seq;
} foc_uart_status_t;

typedef struct {
    uint8_t state;
    uint8_t index;
    uint8_t length;
    uint8_t frame[FOC_UART_MAX_FRAME];
} foc_uart_parser_t;

void foc_uart_parser_init(foc_uart_parser_t *parser);
/* Returns 1 for a complete valid command, -1 for a bad frame, 0 otherwise. */
int foc_uart_parser_feed(foc_uart_parser_t *parser, uint8_t byte, foc_uart_command_t *command);
uint16_t foc_uart_crc16(const uint8_t *data, uint32_t length);
int foc_uart_sequence_is_new(uint8_t previous, uint8_t next);
int foc_uart_command_expired(uint32_t now_ms, uint32_t last_ms);
uint8_t foc_uart_encode_command(const foc_uart_command_t *command, uint8_t *out, uint8_t capacity);
uint8_t foc_uart_encode_status(const foc_uart_status_t *status, uint8_t *out, uint8_t capacity);

#endif
