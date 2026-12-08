#ifndef FOC_UART_CONTROL_HOST_STUB_H
#define FOC_UART_CONTROL_HOST_STUB_H

#include <math.h>
#include <stdint.h>
#include "foc_mit_math.h"
#include "foc_uart_control.h"

#define THIS_MOTOR_ID 0x56u
#define FOC_MODE_STOP 0u
#define FOC_MODE_MIT_MODE 5u

typedef struct {
    struct { uint8_t run_mode; uint8_t fault_flag; uint64_t fault_code; } control;
    struct { uint8_t encoder_lose_flag; } motor;
    struct { float cum_angle; float mech_speed; } angle;
    struct { float iq_ref; float id_ref; float iq; } current;
} foc_t;

extern foc_t foc;
extern uint8_t calibration_result;
extern uint8_t control_mode;
extern volatile uint32_t g_system_tick_1ms;

uint32_t __get_PRIMASK(void);
void __disable_irq(void);
void __enable_irq(void);
uint32_t uart_read(uint8_t *data, uint32_t capacity);
void uart_send(const uint8_t *data, uint32_t length);
uint8_t uart_take_rx_error(void);
uint8_t foc_set_run_mode(uint8_t mode);
uint8_t foc_set_mit_command(const foc_mit_request_t *request);

#endif
