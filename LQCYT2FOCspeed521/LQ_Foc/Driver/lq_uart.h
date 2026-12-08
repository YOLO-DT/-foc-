
/******************************************************************************
* @file    lq_uart_printf.h
* @brief   UART底层初始化配置GPIO/时钟/中断
* @author  长秋科技 chiusir
 * @note   1. GPIO配置: TX推挽输出, RX高阻输入
 *         2. 时钟配置: 80MHz源时钟, 根据波特率自动计算分频系数
 *         3. 中断配置: 绑定SCB5到CPUIntIdx1, 注册中断服务函数
* @version 1.1
* @date    2026.03.22
******************************************************************************/
#ifndef _lq_uart_printf
#define _lq_uart_printf

/**
 * @brief UART工作模式选择
 * @note  接收中断写入PDL环形缓冲区，主循环提取二进制帧
 */
/* Binary motor-control protocol owns this UART; echo is disabled. */

/************************** UART波特率配置 **************************/
/* 选择波特率 */
#define E_UART_BAUD_115200  115200    // 波特率: 115200
#define E_UART_BAUD_230400  230400    // 波特率: 230400 (115200×2)
#define E_UART_BAUD_460800  460800    // 波特率: 460800 (115200×4)
#define E_UART_BAUD_921600  921600    // 波特率: 921600 (115200×8, 误差最小)
#define E_UART_BAUD         460800    // 当前使用的波特率

/************************** UART缓冲区/中断配置 **************************/
/* 本地定义: 缓冲区/中断参数 */
#define E_UART_RING_BUF_SIZE     512             // UART环形缓冲区大小: 512字节
#define E_UART_USER_BUF_SIZE     512             // UART用户缓冲区大小: 512字节

/* 本地变量 */
extern uint8_t g_uart_out_data[128];   // 终端输出TX缓冲区, 128字节
extern uint8_t g_uart_in_data[128];    // UART接收缓冲区, 128字节
extern uint8_t g_uart_rx_ring[E_UART_RING_BUF_SIZE]; // UART环形缓冲区, 512字节
extern uint8_t g_uart_user_buf[E_UART_USER_BUF_SIZE]; // 用户缓冲区


extern cy_stc_scb_uart_context_t   g_stc_uart_context;
extern cy_stc_scb_uart_config_t    g_stc_uart_config;


void uart_init(uint32_t baud);
uint32_t uart_read(uint8_t *data, uint32_t capacity);
void uart_send(const uint8_t *data, uint32_t length);
uint8_t uart_take_rx_error(void);
void lq_printf(void *fmt, ...);

/* Local Macro for Termnal Print */
#define uart_put_str(...) lq_printf(__VA_ARGS__)
#define TERM_PRINT_L(...)

#endif /* _lq_uart_printf */

