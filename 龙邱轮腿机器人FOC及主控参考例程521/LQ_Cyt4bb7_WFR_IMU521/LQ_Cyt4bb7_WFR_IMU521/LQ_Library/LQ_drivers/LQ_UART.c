/*******************************************************************************
 * @file                LQ_UART.c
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

#include "include.h"
#include "Config.h"
#include "LQ_UART.h"


/* 全局接收缓冲区 - 11个通道独立缓冲区 二维数组 */
uint8_t g_uart_buf[11][UART_RX_BUF_SIZE];

/* 外部串口上下文 */
cy_stc_scb_uart_context_t uartx_context[11];

/* 串口回调函数数组 */
static LQ_UART_Callback_t uart_callbacks[11] = {NULL};


/*=======================================================================
 * 以下为中断服务函数，注意，不管是接收完成还是发送完成都会触发中断
 * 用户若只接收处理 则无需关心以下函数，但必须存在！
 *=======================================================================*/
void UART0_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB0 , &uartx_context[0]) ; }
void UART1_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB1 , &uartx_context[1]) ; }
void UART2_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB2 , &uartx_context[2]) ; }
void UART3_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB3 , &uartx_context[3]) ; }
void UART4_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB4 , &uartx_context[4]) ; }
void UART5_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB5 , &uartx_context[5]) ; }
void UART6_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB6 , &uartx_context[6]) ; }
void UART7_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB7 , &uartx_context[7]) ; }
void UART8_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB8 , &uartx_context[8]) ; }
void UART9_IntrISR(void) { Cy_SCB_UART_Interrupt(SCB9 , &uartx_context[9]) ; }
void UART10_IntrISR(void){ Cy_SCB_UART_Interrupt(SCB10, &uartx_context[10]); }

/*=======================================================================
 * 统一串口事件处理机制
 *=======================================================================*/

/*************************************************************************
*  函数名称：UART_Event_Handler
*  功能说明：串口事件统一处理函数
*  参数说明：events：UART事件标志
*           channel：串口通道号(0-10)
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：在中断上下文中调用用户注册的回调函数
*************************************************************************/
static void UART_Event_Handler(uint32_t events, uint8_t channel)
{
    if (uart_callbacks[channel] != NULL)
    {
        uart_callbacks[channel](events, channel);
    }
}

/*=======================================================================
 * 默认回调处理函数:
 * 统一中断处理 - 11个串口共用一个中断处理逻辑
 * 注意不是所有串口都能用，如SCB1被SPI占用，则不能再用作串口1或I2C1 ！！！
 *=======================================================================*/
void UART0_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 0); }
void UART1_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 1); }
void UART2_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 2); }
void UART3_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 3); }
void UART4_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 4); }
void UART5_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 5); }
void UART6_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 6); }
void UART7_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 7); }
void UART8_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 8); }
void UART9_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 9); }
void UART10_Event(uint32_t locEvents) { UART_Event_Handler(locEvents, 10); }


/*************************************************************************
*  函数名称：LQ_UART_Init_Config(GPIO_UART_RX_t RX_Pin, GPIO_UART_TX_t TX_Pin, uint32_t baudrate, LQ_UART_Callback_t callback)
*  功能说明：初始化串口，开启中断，自动接收
*  参数说明：RX_Pin：串口RX引脚  TX_Pin：串口TX引脚  boadrate：波特率  callback：回调函数指针
*  函数返回：无
*  备    注：LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200, MyUART_Callback);
*************************************************************************/
void LQ_UART_Init_Config(GPIO_UART_RX_t RX_Pin, GPIO_UART_TX_t TX_Pin, uint32_t baudrate, LQ_UART_Callback_t callback)
{
    static cy_stc_gpio_pin_config_t uart_gpio_pin_cfg = {0};   // uart gpio初始化结构体
    static cy_stc_scb_uart_config_t scb_uart_cfg = {0};        // uart 参数配置结构体
    static cy_stc_sysint_irq_t      scb_uart_irq_cfg;          // uart 中断参数配置结构体
    static const uint32_t oversample = 8u;   //过采样因子可选值 {16u, 8u, 12u, 4u};,用于计算波特率

#ifdef CY_INITIAL_TARGET_PERI_FREQ
    static const uint64_t periFreq = (uint64_t)CY_INITIAL_TARGET_PERI_FREQ;
#else
    static const uint64_t periFreq = 80000000ul;
#endif
    uint32_t chl          = (uint32_t)UART_GetChl(TX_Pin);
    
//    /* SCB通道检查 - 防止重复初始化,如果要修改初始化配置呢？ */
//    if(SCB_x[chl]->unCTRL.stcField.u1ENABLED)
//    {
//       if (chl == Debug_Printf)  return;
//       LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul,NULL);
//       /* 打印错误信息 */
//       LQ_Debug_Printf("\n SCB %d has been used, please do not repeat the initialization !!!\r\n", chl);
//       LQ_Debug_Printf("--> Possible reason : UART, SPI or I2C occupy the same SCB channel\r\n");
//       LQ_Debug_Printf("--> LQ_UART.h / LQ_SPI.h / LQ_I2C.h gpio\r\n");
//       return;  // SCB已启用，直接返回避免重复初始化
//    }
    
    uint8_t Rx_port       = (uint8_t)UART_GetModule(RX_Pin);
    uint8_t Rx_pin        = (uint8_t)UART_GetIndex(RX_Pin);
    uint8_t Tx_port       = (uint8_t)UART_GetModule(TX_Pin);
    uint8_t Tx_pin        = (uint8_t)UART_GetIndex(TX_Pin);
    uint8_t act           = (uint8_t)UART_GetHsiom(TX_Pin);
    uint64_t targetFreq   = oversample * baudrate;
    uint64_t div_fp5      = ((uint64_t)periFreq << 5ull);
    uint32_t best_div_fp5 = (uint32_t)(div_fp5 / targetFreq);
    uint16_t pclk         = (uint16_t)PCLK_SCB0_CLOCK + (uint16_t)chl;
    uint16_t irqn         = (chl == 0) ? (uint16_t)scb_0_interrupt_IRQn : (uint16_t)(scb_1_interrupt_IRQn + chl - 1);

    Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); //CLK_HF2 enable 用于TCPWM/SCB/CANFD/ADC
    /* UART_SCB时钟配置 */
    Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)pclk, SCB_DIVIDER_TYPE, SCBx_Clk[chl]);
    Cy_SysClk_PeriphSetFracDivider(
                                   Cy_SysClk_GetClockGroup((en_clk_dst_t)pclk),
                                   SCB_DIVIDER_TYPE, SCBx_Clk[chl],
                                   (uint32_t)(best_div_fp5 >> 5),
                                   (uint32_t)(best_div_fp5 & 0x1F)
                                   );
    Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)pclk), SCB_DIVIDER_TYPE, SCBx_Clk[chl]);

    /* GPIO初始化 */
    uart_gpio_pin_cfg.outVal    = HIGH;                     // 空闲电平状态
    uart_gpio_pin_cfg.driveMode = CY_GPIO_DM_HIGHZ;         // RX
    uart_gpio_pin_cfg.hsiom     = (en_hsiom_sel_t)act;
    Cy_GPIO_Pin_Init((&GPIO->PRT[Rx_port]), Rx_pin, &uart_gpio_pin_cfg);
    uart_gpio_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF; // TX
    Cy_GPIO_Pin_Init((&GPIO->PRT[Tx_port]), Tx_pin, &uart_gpio_pin_cfg);

    /* UART配置 */
    scb_uart_cfg.uartMode    = CY_SCB_UART_STANDARD;
    scb_uart_cfg.oversample  = oversample;             /* 过采样因子 用于计算目标波特率 */
    scb_uart_cfg.dataWidth   = 8ul;                    /* 数据位 8  */
    scb_uart_cfg.stopBits    = CY_SCB_UART_STOP_BITS_1;/* 停止位 1  */
    scb_uart_cfg.parity      = CY_SCB_UART_PARITY_NONE;/* 校验位 无 */

    /** 根据上述配置初始化串口 **/
    Cy_SCB_UART_DeInit(SCB_x[chl]);
    Cy_SCB_UART_Init(SCB_x[chl], &scb_uart_cfg, &uartx_context[chl]);

    if (chl < UART_MAX_CALLBACKS)
    {
        uart_callbacks[chl] = callback;
    }

    static void (* const eventFunc[])(uint32_t) = {
        UART0_Event, UART1_Event, UART2_Event, UART3_Event,
        UART4_Event, UART5_Event, UART6_Event, UART7_Event,
        UART8_Event, UART9_Event, UART10_Event
    };
    Cy_SCB_UART_RegisterCallback(SCB_x[chl], eventFunc[chl], &uartx_context[chl]);
    Cy_SCB_UART_Enable(SCB_x[chl]);

    static void (* const isrFunc[])(void) = {
        UART0_IntrISR, UART1_IntrISR, UART2_IntrISR, UART3_IntrISR,
        UART4_IntrISR, UART5_IntrISR, UART6_IntrISR, UART7_IntrISR,
        UART8_IntrISR, UART9_IntrISR, UART10_IntrISR
    };

    scb_uart_irq_cfg.sysIntSrc = (cy_en_intr_t)irqn;
    scb_uart_irq_cfg.intIdx = CPUIntIdx4_IRQn;
    scb_uart_irq_cfg.isEnabled = true;
    Cy_SysInt_InitIRQ(&scb_uart_irq_cfg);
    Cy_SysInt_SetSystemIrqVector(scb_uart_irq_cfg.sysIntSrc, isrFunc[chl]);
    NVIC_EnableIRQ(scb_uart_irq_cfg.intIdx);
}

/*************************************************************************
*  函数名称：LQ_UART_Register_Callback(uint8_t channel, LQ_UART_Callback_t callback)
*  功能说明：注册串口事件回调函数
*  参数说明：channel：串口通道号(0-10)  callback：回调函数指针
*  函数返回：无
*  备    注：可以运行时动态修改回调，传入NULL可取消回调
*************************************************************************/
void LQ_UART_Register_Callback(uint8_t channel, LQ_UART_Callback_t callback)
{
    if (channel < UART_MAX_CALLBACKS)
    {
        uart_callbacks[channel] = callback;
    }
}

/*************************************************************************
*  函数名称：UART_PutChar
*  功能说明：UART发送单个字符
*  参数说明：base：SCB外设基地址
*           ch：要发送的字符
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：阻塞发送，等待发送完成
*  示    例： UARTx_PutChar(UART7, "A",)
*************************************************************************/
void UARTx_PutChar(uart_t uart_x, char ch)
{
    Cy_SCB_UART_Put(SCB_x[uart_x], ch);
}

/*************************************************************************
*  函数名称：UART_PutString
*  功能说明：UART发送字符串
*  参数说明：base：SCB外设基地址
*           str：字符串指针（以'\0'结尾）
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：阻塞发送，自动检测字符串结束符
*  示    例： UARTx_PutBuff(UART7, "Hello World!")
*************************************************************************/
void UARTx_PutStr(uart_t uart_x, const char *str)
{
    while (*str)
    {
        Cy_SCB_UART_Put(SCB_x[uart_x], *str++);
    }
}

void LQ_UARTx_PutStr(uart_t uart_x, const char *str)
{
   Cy_SCB_UART_PutString(SCB_x[uart_x], str);
}

/*************************************************************************
*  函数名称：UART_PutBuff
*  功能说明：UART发送数据缓冲区
*  参数说明：base：SCB外设基地址
*           buff：数据缓冲区指针
*           len：数据长度
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：阻塞发送，逐字节发送
*  示    例： UARTx_PutBuf(UART7, "Hello World!", 12)
*************************************************************************/
void UARTx_PutBuf(uart_t uart_x, unsigned char *buf, unsigned long len)
{
    while (len--)
    {
        Cy_SCB_UART_Put(SCB_x[uart_x], *buf);
        buf++;
    }
}

void LQ_UARTx_PutBuf(uart_t uart_x, void *buf, uint32_t len)
{
  Cy_SCB_UART_PutArray(SCB_x[uart_x], buf, len);
}


/*************************************************************************
*  函数名称：LQ_Debug_Printf
*  功能说明：格式化打印到调试串口
*  参数说明：fmt：格式化字符串
*           ...：可变参数
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：最大支持128字节输出，使用SCB7作为调试串口
*************************************************************************/
void LQ_Debug_Printf(void *fmt, ...)
{
    uint8_t uart_out_data[128];
    va_list arg;
    va_start(arg, fmt);
    vsprintf((char *)&uart_out_data[0], (char *)fmt, arg);
    while (Cy_SCB_UART_IsTxComplete(SCB_x[Debug_Printf]) != true) {};
    Cy_SCB_UART_PutArray(SCB_x[Debug_Printf], uart_out_data, strlen((char *)uart_out_data));
    va_end(arg);
}
void lq_printf(void *fmt, ...)
{
    uint8_t uart_out_data[128];
    va_list arg;
    va_start(arg, fmt);
    vsprintf((char *)&uart_out_data[0], (char *)fmt, arg);
    while (Cy_SCB_UART_IsTxComplete(SCB_x[Debug_Printf]) != true) {};
    Cy_SCB_UART_PutArray(SCB_x[Debug_Printf], uart_out_data, strlen((char *)uart_out_data));
    va_end(arg);
}
/*************************************************************************
*  函数名称：UART7_Callback_Example
*  功能说明：串口7回调函数使用示例
*  参数说明：events：UART事件标志
*           channel：串口通道号
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：展示如何处理不同的UART事件,其他UART的回调参考本例自行添加
*************************************************************************/
void UART7_Callback_Example(uint32_t events, uint8_t channel)
{
    switch (events)
    {
    case CY_SCB_UART_TRANSMIT_IN_FIFO_EVENT:  /* UART_FIFO发送中断标志 */
        break;

    case CY_SCB_UART_TRANSMIT_DONE_EVENT:     /* 数据接发送成中断标志  */
        break;

    case CY_SCB_UART_RECEIVE_DONE_EVENT:      /* 接收完成    中断标志  */
        // 开启下一次1字节接收 UART_RX_BUF_SIZE =1
        Cy_SCB_UART_Receive(SCB_x[UART7], &g_uart_buf[channel][0], UART_RX_BUF_SIZE, &uartx_context[channel]);
        // 将接收到的1字节数据回发出去
        UARTx_PutChar(UART7, g_uart_buf[channel][0]); //        Cy_SCB_UART_Put(SCB_x[UART7], g_uart_buf[channel][0]);

        break;

    case CY_SCB_UART_RB_FULL_EVENT:           /* 接收缓存满中断标志    */
        break;

    case CY_SCB_UART_RECEIVE_ERR_EVENT:       /* 接收错误  中断标志    */
        break;

    case CY_SCB_UART_TRANSMIT_ERR_EVENT:      /* 发送错误  中断标志    */
        break;

    default:
        break;
    }
}

/*************************************************************************
*  函数名称：Test_UART_Callback
*  功能说明：测试串口回调机制
*  参数说明：无
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：展示如何使用LQ_UART_Init_Config和LQ_UART_Register_Callback
*************************************************************************/
void Test_UART_Callback(void)
{
    GPIO_LED_Init();

    /* 方法1：在初始化时直接注册回调函数 */
    // LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, UART7_Callback_Example);

    /* 方法2：先初始化，再单独注册回调函数 */
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    LQ_UART_Register_Callback(UART7, UART7_Callback_Example);
    delay_ms(50);
    // UARTx_PutStr(UART7, "UART Callback Test \r\n");
    LQ_Debug_Printf("UART Callback Test \r\n");

    while (1)
    {
        LED_Ctrl(LED1, RVS);
        delay_ms(500);  // 0.5秒闪烁
    }
}


/*************************************************************************
*  函数名称：BluetoothClf
*  功能说明：蓝牙串口回调函数
*  参数说明：events：UART事件标志
*           channel：串口通道号
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：接收数据后回发
*************************************************************************/
void BluetoothClf(uint32_t events, uint8_t channel)
{
   if(CY_SCB_UART_RECEIVE_DONE_EVENT)      /* 接收完成    中断标志  */
   {
     // 开启下一次 1字节接收 g_uart_buf[channel][0]
     Cy_SCB_UART_Receive(SCB_x[UART7], &g_uart_buf[channel][0], UART_RX_BUF_SIZE, &uartx_context[channel]);
     // 将接收到的1字数据回发出去
     Cy_SCB_UART_Put(SCB_x[UART7], g_uart_buf[channel][0]);      // UART_PutChar(SCB7, g_uart_buf[channel][0]);
   }
}

/*************************************************************************
*  函数名称：Test_Bluetooth
*  功能说明：蓝牙串口测试
*  参数说明：无
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：测试蓝牙模块通信功能
*************************************************************************/
void Test_Bluetooth(void)
{
    uint8_t cnt = 0;
    GPIO_LED_Init();
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, BluetoothClf);
    LQ_Debug_Printf("\nUART TEST (driver ver=%d.%d)\n\r", CY_SCB_DRV_VERSION_MAJOR, CY_SCB_DRV_VERSION_MINOR);
    while (1)
    {
        LQ_Debug_Printf("Long Qiu Ke Ji %d \r\n", cnt++);
        LED_Ctrl(LED1, RVS);
        delay_ms(500);
    }
}
