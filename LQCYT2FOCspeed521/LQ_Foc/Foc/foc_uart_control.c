#if defined(FOC_UART_CONTROL_HOST_TEST)
#include "../../tests/foc_uart_control_host_stub.h"
#else
#include "allheader.h"
#endif
#include "foc_uart_protocol.h"

#define UART_FIRST_POSITION_ERROR_RAD 0.05f
#define UART_POSITION_ERROR_LIMIT_RAD 0.10f

static foc_uart_parser_t s_parser;
static uint32_t s_last_command_tick;
static uint8_t s_last_seq;
static uint8_t s_have_seq;
static uint8_t s_result;
static volatile uint8_t s_estop_latched;

void foc_uart_control_init(void)
{
    foc_uart_parser_init(&s_parser);
    s_last_command_tick = g_system_tick_1ms;
    s_last_seq = 0u;
    s_have_seq = 0u;
    s_result = FOC_UART_RESULT_NOT_READY;
    /* The latch may already have been set by the PWM interrupt. */
}

void foc_uart_control_emergency_stop(void)
{
    s_estop_latched = 1u;
    foc.control.run_mode = FOC_MODE_STOP;
    control_mode = FOC_MODE_STOP;
    foc.current.iq_ref = 0.0f;
    foc.current.id_ref = 0.0f;
}

uint8_t foc_uart_control_is_estop_latched(void)
{
    return s_estop_latched;
}

static void accept_command(const foc_uart_command_t *command)
{
    foc_mit_request_t request;
    uint8_t entering_mit;
    if (command->motor_id != THIS_MOTOR_ID) {
        s_result = FOC_UART_RESULT_BAD_ID;
        return;
    }
    if (command->mode != FOC_MODE_STOP && command->mode != FOC_MODE_MIT_MODE) {
        s_result = FOC_UART_RESULT_BAD_MODE;
        return;
    }
    request.q_ref = command->q_ref;
    request.dq_ref = command->dq_ref;
    request.kp = command->kp;
    request.kd = command->kd;
    request.iq_ff = command->iq_ff;
    if (!foc_mit_request_valid(&request)) {
        s_result = FOC_UART_RESULT_BAD_VALUE;
        return;
    }
    if (command->mode == FOC_MODE_STOP) {
        foc_set_run_mode(FOC_MODE_STOP);
        s_last_command_tick = g_system_tick_1ms;
        s_last_seq = command->seq;
        s_have_seq = 1u;
        s_result = FOC_UART_RESULT_OK;
        return;
    }
    if (s_estop_latched) {
        s_result = FOC_UART_RESULT_ESTOP;
        return;
    }
    if (s_have_seq) {
        if (!foc_uart_sequence_is_new(s_last_seq, command->seq)) {
            s_result = FOC_UART_RESULT_STALE_SEQ;
            return;
        }
    }
    if (calibration_result != 0u || foc.control.fault_flag || foc.motor.encoder_lose_flag) {
        s_result = FOC_UART_RESULT_NOT_READY;
        return;
    }
    entering_mit = (foc.control.run_mode != FOC_MODE_MIT_MODE);
    if (fabsf(request.q_ref - foc.angle.cum_angle) >
        (entering_mit ? UART_FIRST_POSITION_ERROR_RAD : UART_POSITION_ERROR_LIMIT_RAD) ||
        (entering_mit && (request.dq_ref != 0.0f || request.iq_ff != 0.0f))) {
        s_result = FOC_UART_RESULT_BAD_VALUE;
        return;
    }
    if (foc_set_mit_command(&request) != 0u) {
        s_result = FOC_UART_RESULT_NOT_READY;
        return;
    }
    s_last_command_tick = g_system_tick_1ms;
    s_last_seq = command->seq;
    s_have_seq = 1u;
    s_result = FOC_UART_RESULT_OK;
}

void foc_uart_control_poll(void)
{
    uint8_t rx[64];
    uint32_t n;
    uint32_t i;
    uint32_t budget = 128u;
    foc_uart_command_t command;
    int parse_result;
    if (foc.control.run_mode == FOC_MODE_MIT_MODE &&
        foc_uart_command_expired(g_system_tick_1ms, s_last_command_tick)) {
        foc_set_run_mode(FOC_MODE_STOP);
        s_have_seq = 0u;
        s_result = FOC_UART_RESULT_TIMEOUT;
    }
    if (uart_take_rx_error()) {
        foc_uart_parser_init(&s_parser);
        s_result = FOC_UART_RESULT_BAD_FRAME;
    }
    while (budget != 0u) {
        n = uart_read(rx, (budget > sizeof(rx)) ? sizeof(rx) : budget);
        if (n == 0u) break;
        if (uart_take_rx_error()) {
            foc_uart_parser_init(&s_parser);
            s_result = FOC_UART_RESULT_BAD_FRAME;
            break;
        }
        budget -= n;
        for (i = 0u; i < n; ++i) {
            parse_result = foc_uart_parser_feed(&s_parser, rx[i], &command);
            if (parse_result > 0) accept_command(&command);
            else if (parse_result < 0) s_result = FOC_UART_RESULT_BAD_FRAME;
        }
    }
}

void foc_uart_control_send_status(void)
{
    foc_uart_status_t status;
    uint8_t frame[FOC_UART_MAX_FRAME];
    uint8_t length;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    status.motor_id = THIS_MOTOR_ID;
    status.mode = (uint8_t)foc.control.run_mode;
    status.fault_code = foc.control.fault_code;
    status.q = foc.angle.cum_angle;
    status.dq = foc.angle.mech_speed;
    status.iq = foc.current.iq;
    if (primask == 0u) __enable_irq();
    status.result = s_estop_latched ? FOC_UART_RESULT_ESTOP : s_result;
    status.seq = s_last_seq;
    length = foc_uart_encode_status(&status, frame, sizeof(frame));
    if (length != 0u) uart_send(frame, length);
}
