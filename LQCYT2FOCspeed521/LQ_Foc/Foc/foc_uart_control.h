#ifndef FOC_UART_CONTROL_H
#define FOC_UART_CONTROL_H

#include <stdint.h>

enum {
    FOC_UART_RESULT_OK = 0,
    FOC_UART_RESULT_BAD_FRAME = 1,
    FOC_UART_RESULT_BAD_ID = 2,
    FOC_UART_RESULT_BAD_VALUE = 3,
    FOC_UART_RESULT_NOT_READY = 4,
    FOC_UART_RESULT_STALE_SEQ = 5,
    FOC_UART_RESULT_TIMEOUT = 6,
    FOC_UART_RESULT_BAD_MODE = 7,
    FOC_UART_RESULT_ESTOP = 8
};

void foc_uart_control_init(void);
void foc_uart_control_poll(void);
void foc_uart_control_send_status(void);
void foc_uart_control_emergency_stop(void);
uint8_t foc_uart_control_is_estop_latched(void);

#endif
