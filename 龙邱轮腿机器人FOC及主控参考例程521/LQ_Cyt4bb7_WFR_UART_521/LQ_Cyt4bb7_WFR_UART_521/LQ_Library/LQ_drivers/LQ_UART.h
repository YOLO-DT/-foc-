/*******************************************************************************
 * @file                LQ_UART.h
 * @brief               本文件是LQ_CYT4BB7_Library 软件开源库文件的一部分
 * @copyright           版权所有 (C) 2025-2026 北京龙邱科技有限公司
 * @website             http://www.lqist.cn
 * @taobao              http://longqiu.taobao.com
 *
 * @description         龙邱科技 CYT4BB7核心板驱动库声明
 *
 * 开发环境配置:
 *   - 使用环境 : IAR Systems 9.40.1
 *   - 目标芯片 : CYT4BB7 (Dual Core M7, cFlash:4MB wFlash:256KB RAM:758KB 144Pins)
 *   - 外置晶振 : 16.000MHz
 *   - 系统PLL  : 100MHz + 250MHz + 250MHz
 *
 * 本文件遵循GPL-3.0开源协议发布，旨在为CYT4BB7芯片嵌入式系统设计提供快速上手开发基于CYT4BB7的应用程序的参考实现
 * 商业用途（包括单位使用）需提前联系作者获得授权
 *
 * GPL-3.0 许可证声明摘要:
 * 1. 允许自由使用、修改、分发本软件
 * 2. 分发修改后的版本时，必须以相同许可证发布
 * 3. 必须保留原始版权声明和许可证信息
 * 4. 不提供任何担保，使用风险自负
 * 5. 完整协议文本请参见项目根目录 LICENSE 文件
 *
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026年3月24日
 *******************************************************************************/

#ifndef LQ_UART_H_
#define LQ_UART_H_

#include "gpio/cy_gpio.h"
#include "scb/cy_scb_uart.h"
#include "sysclk/cy_sysclk.h"
#include "sysint/cy_sysint.h"
#include <stdarg.h>
#include "Config.h"
#include "LQ_LED.h"

/* 接收缓冲区大小 - 每个通道字节 */
#define UART_RX_BUF_SIZE    1

/* 串口最大回调数量 */
#define UART_MAX_CALLBACKS  11

/* 全局接收缓冲区 - 11个通道独立缓冲区 */
extern uint8_t g_uart_buf[11][UART_RX_BUF_SIZE];

/* 外部串口上下文 */
extern cy_stc_scb_uart_context_t uartx_context[11];

/*=======================================================================
 * 串口回调机制定义
 *=======================================================================*/

/**
 * @brief 串口事件回调函数类型
 * @param events UART事件标志 (CY_SCB_UART_*_EVENT)
 * @param channel 串口通道号 (0-10)
 * @note 回调函数在中断上下文中执行，请保持简短高效
 */
typedef volatile void (*LQ_UART_Callback_t)(uint32_t events, uint8_t channel);

//----------------------------------------------------------------------

/* 获取UART对应GPIO 端口 */
#define UART_GetModule(GPIO_NAME)  ((GPIO_NAME >>4)& 0xFF)
/* 获取UART对应GPIO 引脚 */
#define UART_GetIndex(GPIO_NAME)   ((GPIO_NAME>>0) & 0xF)
/* 获取UART对应 复用 */
#define UART_GetHsiom(GPIO_NAME)   ((GPIO_NAME>>12) & 0xFF)
/* 获取UART对应 通道 */
#define UART_GetChl(GPIO_NAME)     ((GPIO_NAME>>20) & 0xF)


typedef enum
{
    UART0_RX_P00_0  = 0x011000,

    UART1_RX_P18_0  = 0x111120,
    UART1_RX_P20_3  = 0x111143,

    UART2_RX_P14_0  = 0x2130E0,
    UART2_RX_P19_0  = 0x213130,

    UART3_RX_P13_0  = 0x3110D0,
    UART3_RX_P17_1  = 0x311111,

    UART4_RX_P06_0  = 0x411060,
    UART4_RX_P10_0  = 0x4110A0,

    UART5_RX_P04_0  = 0x511040,
    UART5_RX_P07_0  = 0x511070,

    UART6_RX_P03_0  = 0x611030,
    UART6_RX_P21_7  = 0x611157,

    UART7_RX_P02_0  = 0x711020,
    UART7_RX_P23_0  = 0x711170,

    UART8_RX_P12_0  = 0x8110C0,

    UART9_RX_P15_0  = 0x9110F0,

}GPIO_UART_RX_t;

typedef enum
{
  UART0_TX_P00_1  = 0x011001,

  UART1_TX_P18_1  = 0x111121,
  UART1_TX_P20_4  = 0x111144,

  UART2_TX_P14_1  = 0x2130E1,
  UART2_TX_P19_1  = 0x213131,

  UART3_TX_P13_1  = 0x3110D1,
  UART3_TX_P17_2  = 0x311112,

  UART4_TX_P06_1  = 0x411061,
  UART4_TX_P10_1  = 0x4110A1,

  UART5_TX_P04_1  = 0x511041,
  UART5_TX_P07_1  = 0x511071,

  UART6_TX_P03_1  = 0x611031,
  UART6_TX_P22_1  = 0x611161,

  UART7_TX_P02_1  = 0x711021,
  UART7_TX_P23_1  = 0x711171,

  UART8_TX_P12_1  = 0x8110C1,

  UART9_TX_P15_1  = 0x9110F1,

}GPIO_UART_TX_t;


typedef enum
{
  UART0  = 0,
  UART1 ,
  UART2 ,
  UART3 ,
  UART4 ,
  UART5 ,
  UART6 ,
  UART7 ,
  UART8 ,
  UART9 ,
  UART10
}uart_t;


/*=======================================================================
 * API函数声明
 *=======================================================================*/

/**
 * @brief 串口初始化 - 自动开启中断和接收
 * @param RX_Pin 接收引脚
 * @param TX_Pin 发送引脚
 * @param boadrate 波特率
 * @param callback 串口事件回调函数，传入NULL表示不使用回调
 * @note 初始化后自动开启中断，接收数据存放在 g_uart_buf[channel] 中
 */
void LQ_UART_Init_Config(GPIO_UART_RX_t RX_Pin, GPIO_UART_TX_t TX_Pin, uint32_t boadrate, LQ_UART_Callback_t callback);

/**
 * @brief 获取指定通道的接收缓冲区
 * @param channel 串口通道号(0-10)
 * @return 指向缓冲区的指针
 */
static inline uint8_t* UART_GetRxBuf(uint8_t channel)
{
    return (channel < 11) ? g_uart_buf[channel] : NULL;
}

/**
 * @brief 通过串口号发送单个字符
 */
void UARTx_PutChar(uart_t uart_x, char ch);

/**
 * @brief 通过串口号发送字符串（以'\0'结尾）
 */
void UARTx_PutStr(uart_t uart_x, const char *str);
void LQ_UARTx_PutStr(uart_t uart_x, const char *str);
/**
 * @brief 通过串口号发送数据缓冲区
 */
void UARTx_PutBuf(uart_t uart_x, unsigned char *buf, unsigned long len);
void LQ_UARTx_PutBuf(uart_t uart_x, void *buf, uint32_t len);
/**
 * @brief 格式化打印(到Debug_Printf)
 */
void LQ_Debug_Printf(void *fmt, ...);
void lq_printf(void *fmt, ...);
/**
 * @brief 格式化打印(到Printf_Uartx0)
 */
void LQ_Printf0(void *fmt, ...);

void Test_Bluetooth(void);
void Test_UART_Callback(void);
void UART7_Callback_Example(uint32_t events, uint8_t channel);

/**
 * @brief 注册串口事件回调函数
 * @param channel 串口通道号 (0-10)
 * @param callback 回调函数指针，传入NULL可以取消回调
 * @note 可以在运行时动态修改回调函数
 */
void LQ_UART_Register_Callback(uint8_t channel, LQ_UART_Callback_t callback);

#endif


