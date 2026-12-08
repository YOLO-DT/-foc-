#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "foc_uart_control_host_stub.h"
#include "foc_uart_protocol.h"

foc_t foc;
uint8_t calibration_result;
uint8_t control_mode;
volatile uint32_t g_system_tick_1ms;

static uint8_t rx_queue[512];
static uint32_t rx_head;
static uint32_t rx_tail;
static uint8_t rx_error;
static uint8_t last_status[FOC_UART_MAX_FRAME];
static uint32_t last_status_length;
static foc_mit_request_t last_request;

uint32_t __get_PRIMASK(void) { return 0u; }
void __disable_irq(void) {}
void __enable_irq(void) {}

uint32_t uart_read(uint8_t *data, uint32_t capacity)
{
    uint32_t count = 0u;
    while (count < capacity && rx_tail < rx_head) data[count++] = rx_queue[rx_tail++];
    if (rx_tail == rx_head) rx_tail = rx_head = 0u;
    return count;
}

void uart_send(const uint8_t *data, uint32_t length)
{
    assert(length <= sizeof(last_status));
    memcpy(last_status, data, length);
    last_status_length = length;
}

uint8_t uart_take_rx_error(void)
{
    uint8_t result = rx_error;
    rx_error = 0u;
    if (result) rx_tail = rx_head = 0u;
    return result;
}

uint8_t foc_set_run_mode(uint8_t mode)
{
    assert(mode == FOC_MODE_STOP);
    foc.control.run_mode = mode;
    return 0u;
}

uint8_t foc_set_mit_command(const foc_mit_request_t *request)
{
    last_request = *request;
    foc.control.run_mode = FOC_MODE_MIT_MODE;
    return 0u;
}

static void enqueue(const uint8_t *data, uint32_t length)
{
    assert(rx_head + length <= sizeof(rx_queue));
    memcpy(&rx_queue[rx_head], data, length);
    rx_head += length;
}

static void send_command(uint8_t seq, uint8_t mode, float q_ref, uint8_t corrupt_crc)
{
    foc_uart_command_t command = {THIS_MOTOR_ID, mode, q_ref, 0.0f, 2.0f, 0.1f, 0.0f, seq};
    uint8_t frame[FOC_UART_MAX_FRAME];
    uint8_t length = foc_uart_encode_command(&command, frame, sizeof(frame));
    assert(length == 30u);
    if (corrupt_crc) frame[length - 1u] ^= 0x80u;
    enqueue(frame, length);
    foc_uart_control_poll();
}

static uint8_t status_result(void)
{
    foc_uart_control_send_status();
    assert(last_status_length == 31u);
    assert(foc_uart_crc16(&last_status[2], last_status_length - 4u) ==
           ((uint16_t)last_status[last_status_length - 2u] |
           ((uint16_t)last_status[last_status_length - 1u] << 8)));
    return last_status[8];
}

int main(void)
{
    calibration_result = 0u;
    foc.control.run_mode = FOC_MODE_STOP;
    foc_uart_control_init();
    send_command(254u, FOC_MODE_MIT_MODE, 0.0f, 0u);
    assert(foc.control.run_mode == FOC_MODE_MIT_MODE);
    assert(status_result() == FOC_UART_RESULT_OK);
    send_command(255u, FOC_MODE_MIT_MODE, 0.2f, 0u);
    assert(status_result() == FOC_UART_RESULT_BAD_VALUE);
    send_command(255u, FOC_MODE_MIT_MODE, 0.01f, 0u);
    assert(last_request.q_ref == 0.01f);
    send_command(255u, FOC_MODE_MIT_MODE, 0.02f, 0u);
    assert(status_result() == FOC_UART_RESULT_STALE_SEQ);
    g_system_tick_1ms = 99u;
    foc_uart_control_poll();
    assert(foc.control.run_mode == FOC_MODE_MIT_MODE);
    g_system_tick_1ms = 100u;
    foc_uart_control_poll();
    assert(foc.control.run_mode == FOC_MODE_STOP);
    assert(status_result() == FOC_UART_RESULT_TIMEOUT);
    send_command(0u, FOC_MODE_MIT_MODE, 0.0f, 0u);
    assert(foc.control.run_mode == FOC_MODE_MIT_MODE);
    g_system_tick_1ms = 150u;
    send_command(1u, FOC_MODE_MIT_MODE, 0.0f, 1u);
    assert(status_result() == FOC_UART_RESULT_BAD_FRAME);
    g_system_tick_1ms = 200u;
    foc_uart_control_poll();
    assert(foc.control.run_mode == FOC_MODE_STOP);
    send_command(1u, FOC_MODE_MIT_MODE, 0.0f, 0u);
    assert(foc.control.run_mode == FOC_MODE_MIT_MODE);
    g_system_tick_1ms = 300u;
    send_command(2u, FOC_MODE_MIT_MODE, 0.08f, 0u);
    assert(foc.control.run_mode == FOC_MODE_STOP);
    assert(status_result() == FOC_UART_RESULT_BAD_VALUE);
    foc_uart_control_emergency_stop();
    send_command(2u, FOC_MODE_MIT_MODE, 0.0f, 0u);
    assert(foc.control.run_mode == FOC_MODE_STOP);
    assert(status_result() == FOC_UART_RESULT_ESTOP);
    return 0;
}
