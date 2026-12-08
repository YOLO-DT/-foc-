/*******************************************************************************
 * @file                LQ_TIMER.c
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
#include "LQ_TIMER.h"

/* 定时器回调函数数组
 * 支持多个定时器通道自定义回调函数，
 * 初始化时传入函数地址
 * 此数组用户无需关心
*/
static LQ_Timer_Callback_t timer_callbacks[TIMER_MAX_CALLBACKS] = {NULL};

/*************************************************************************
*  函数名称：void LED0_timer_Callback(void)
*  功能说明：定时器中断回调函数（示例）
*  参数说明：无
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  用于演示定时器中断功能，翻转一次LED
*************************************************************************/
void LED0_timer_Callback(void)
{
  LED_Ctrl(LEDR, RVS);
}
/*************************************************************************
*  函数名称：void LED1_timer_Callback(void)
*  功能说明：定时器中断回调函数（示例）
*  参数说明：无
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  用于演示定时器中断功能，翻转一次LED
*************************************************************************/
void LED1_timer_Callback(void)
{
  LED_Ctrl(LEDG, RVS);
}
/*************************************************************************
*  函数名称：void LEDG_timer_Callback(void)
*  功能说明：定时器中断回调函数（示例）
*  参数说明：无
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  用于演示定时器中断功能，翻转一次LED
*************************************************************************/
void LED2_timer_Callback(void)
{
  LED_Ctrl(LEDB, RVS);
}

/* ===================================================================== */
/*************************************************************************
*  函数名称：void Timer_Handler(void)
*  功能说明：定时器中断处理函数,旧版16位方式，不支持TCPWM#2
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：定时器通道很多参考 GPIO_TCP_t 枚举，这里仅例举了几个，有需要可以自行添加
*************************************************************************/
extern void LQ_Timer_Handler(void);
void LQ_Timer_HandlerXXXX(void)
{
    /* TCPWM0_GRP0_CNT2 通道2 对应输入参数 P06_5_TCP_2 */
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP0_CNT2))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP0_CNT2);
        /* USER CODE*/
    }
   /**  用到TCP几在此扩充就行 **/

}


/*************************************************************************
*  函数名称：void Test_LQ_timer(void)
*  功能说明：定时器测试
*  参数说明：无
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  演示两种定时器使用方式：
  1. LQ_Init_Timer：传统接口，支持16位定时器
  2. LQ_Timer_InitMs：高精度接口，支持32位定时器，时间单位直观
*************************************************************************/
void Test_LQ_timer(void)
{
  GPIO_LED_Init();
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200,NULL);
  delay_ms(10);
  LQ_Debug_Printf("Test LQ timer \n\r");

  /*
    方式1：传统接口 - LQ_Init_Timer,支持所有TCPMW定时器
    定时时间 = 100000 * 8 / 1000000 = 0.01s = 100ms
  */
//   LQ_Init_Timer(P06_5_TCP_2, 10000, CY_TCPWM_PRESCALER_DIVBY_8);

  /*
    方式1：高精度接口 - LQ_Timer_InitMs（推荐）
    直接传入ms时间，更直观，使用TCPM0#2的32位8个定时器，最大可达71分钟
  */

  Timer_Init_us(Timer32_CH0, 1000, LED0_timer_Callback);  // 1000us周期中断
  Timer_Init_ms(Timer32_CH1, 100, LED1_timer_Callback);   // 100ms周期中断
  Timer_Init_cs(Timer32_CH2, 1, LED2_timer_Callback);     // 1s周期中断

  while(1)
  {
    delay_ms(1000);  // 1秒延时
    LQ_Debug_Printf("Timer Test Running...\n\r");
  }
}




/*************************************************************************
*  函数名称：void Timer32_Handler(void)
*  功能说明：32位定时器中断处理函数（Group #2）
*  参数说明：无
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：32位定时器通道（TCPWM0 Group #2） 此函数内部调用，用户无需关心
*************************************************************************/
void Timer32_Handler(void)
{
    /* 32位定时器通道0 */
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT0))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT0);  // 清除中断标志位
        if(timer_callbacks[0] != NULL) { timer_callbacks[0](); }
    }
    /*32位定时器通道1*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT1))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT1);
        if(timer_callbacks[1] != NULL) { timer_callbacks[1](); }
    }
    /*32位定时器通道2*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT2))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT2);
        if(timer_callbacks[2] != NULL) { timer_callbacks[2](); }
    }
    /*32位定时器通道3*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT3))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT3);
        if(timer_callbacks[3] != NULL) { timer_callbacks[3](); }
    }
    /*32位定时器通道4*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT4))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT4);
        if(timer_callbacks[4] != NULL) { timer_callbacks[4](); }
    }
    /*32位定时器通道5*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT5))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT5);
        if(timer_callbacks[5] != NULL) { timer_callbacks[5](); }
    }
    /*32位定时器通道6*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT6))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT6);
        if(timer_callbacks[6] != NULL) { timer_callbacks[6](); }
    }
    /*32位定时器通道7*/
    if(Cy_Tcpwm_Counter_GetTC_IntrMasked(TCPWM0_GRP2_CNT7))
    {
        Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP2_CNT7);
        if(timer_callbacks[7] != NULL) { timer_callbacks[7](); }
    }
}

/*************************************************************************
*  函数名称：void LQ_Init_Timer(GPIO_TCP_t pin, uint16_t tim, cy_en_tcpwm_clk_prescalers_t pre)
*  功能说明：初始化定时器（传统接口，支持16位和32位定时器）
*  参数说明：pin：定时器通道
             tim：计数周期（2-65535）
             pre：分频值（1/2/4/8/16/32/64/128）
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：
  这里用到的是定时器模块，对应引脚并未使用。（与PWM、编码器公用）

  时钟频率：1MHz (80MHz / 80)
  定时时间计算：tim * pre / 1000000 秒

  例如：
    LQ_Init_Timer(P06_5_TCP_2, 10000, CY_TCPWM_PRESCALER_DIVBY_4);
    定时时间 = 10000 * 4 / 1000000 = 0.04s = 40ms

    LQ_Init_Timer(P06_5_TCP_2, 1000, CY_TCPWM_PRESCALER_DIVBY_1);
    定时时间 = 1000 * 1 / 1000000 = 0.001s = 1ms
*************************************************************************/
void LQ_Init_Timer(GPIO_TCP_t pin, uint16_t tim, cy_en_tcpwm_clk_prescalers_t pre)
{
  cy_stc_tcpwm_counter_config_t static timer_cfg = {0u};  /* 定时器配置结构体 */
  cy_stc_sysint_irq_t static timer_irq_cfg;        /* 中断配置结构体   */
  uint8_t group = (uint8_t)TCP_GetGroup(pin);             /* 获取TIMER分组   */
  uint16_t chl = TCP_GetChl(pin);                         /* 获取TIMER通道   */

  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[group].CNT[chl]);

  if(TCPWMx_GRPx_CNTx_PWM->unCTRL.stcField.u1ENABLED) // 检查当前通道是否已被占用
  {
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    LQ_Debug_Printf(" TCPWM0_GRP[%d]_CNT[%d]Has been used !!! \r\n --> LQ_TMER.h\r\n",group,chl);
    return;  // 通道已启用，说明有重复使用，返回错误
  }
  /*获取PWM时钟和中断号 与分组和通道有关*/
  uint16_t PCLK_TCPWM_Num;
  uint16_t tcpwm_x_interrupts_x_IRQn;
  if(group == 0)
  {
    PCLK_TCPWM_Num = (uint16_t)PCLK_TCPWM0_CLOCKS0 + chl;
    tcpwm_x_interrupts_x_IRQn = (uint16_t)tcpwm_0_interrupts_0_IRQn+chl;
  }else if(group == 1)
  {
    PCLK_TCPWM_Num = (uint16_t)PCLK_TCPWM0_CLOCKS256 + chl;
    tcpwm_x_interrupts_x_IRQn = (uint16_t)tcpwm_0_interrupts_256_IRQn+chl;
  }else if(group == 2)
  {
    PCLK_TCPWM_Num = (uint16_t)PCLK_TCPWM0_CLOCKS512 + chl;
    tcpwm_x_interrupts_x_IRQn = (uint16_t)tcpwm_0_interrupts_512_IRQn+chl;
  }

  Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); //CLK_HF2 enable 用于TCPWM/SCB/CANFD/ADC
  /* Assign a programmable divider for TCPWM1_GRP0_CNT0 */
  Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)PCLK_TCPWM_Num, (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_TIMER_NUM);
  Cy_SysClk_PeriphSetDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num), (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_TIMER_NUM, TCPWM_DIVIDER_TIMER_VALUE);
  Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num), (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_TIMER_NUM);

  /* TCPWM做定时器初始化结构体配置 */
  {
    timer_cfg.period             = tim - 1;
    timer_cfg.clockPrescaler     = pre;
    timer_cfg.runMode            = CY_TCPWM_COUNTER_CONTINUOUS;
    timer_cfg.countDirection     = CY_TCPWM_COUNTER_COUNT_UP;
    timer_cfg.compareOrCapture   = CY_TCPWM_COUNTER_MODE_COMPARE;
    timer_cfg.interruptSources   = CY_TCPWM_INT_ON_TC;  // 启用周期匹配中断
    timer_cfg.capture0InputMode  = CY_TCPWM_INPUT_LEVEL;
    timer_cfg.reloadInputMode    = CY_TCPWM_INPUT_LEVEL;
    timer_cfg.startInputMode     = CY_TCPWM_INPUT_LEVEL;
    timer_cfg.stopInputMode      = CY_TCPWM_INPUT_LEVEL;
    timer_cfg.capture1InputMode  = CY_TCPWM_INPUT_LEVEL;
    timer_cfg.countInputMode     = CY_TCPWM_INPUT_LEVEL;
    timer_cfg.countInput         = 1uL;
  }

  /* Initialize TCPWM0_GPR0_CNT0 as Timer/Counter & Enable */
  Cy_Tcpwm_Counter_Init(TCPWMx_GRPx_CNTx_PWM, &timer_cfg);
  Cy_Tcpwm_Counter_Enable(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_TriggerStart(TCPWMx_GRPx_CNTx_PWM);

  /* Enable Interrupt */
  Cy_Tcpwm_Counter_SetTC_IntrMask(TCPWMx_GRPx_CNTx_PWM);
  /* 定时器中断结构体配置 */
  {
    timer_irq_cfg.sysIntSrc  = (cy_en_intr_t)tcpwm_x_interrupts_x_IRQn;
    timer_irq_cfg.intIdx     = CPUIntIdx3_IRQn;
    timer_irq_cfg.isEnabled  = true;
  }

  Cy_SysInt_InitIRQ(&timer_irq_cfg);
  Cy_SysInt_SetSystemIrqVector(timer_irq_cfg.sysIntSrc, LQ_Timer_Handler);
  /* Set the Interrupt Priority & Enable the Interrupt */
  NVIC_SetPriority(CPUIntIdx3_IRQn, 3ul);  // 设置中断优先级
  NVIC_ClearPendingIRQ(CPUIntIdx3_IRQn);
  NVIC_EnableIRQ(CPUIntIdx3_IRQn);

}

//==========================================  这是分割线,以下是TCPWM0_GRP2做定时器 ==================================================

/*************************************************************************
*  函数名称：static void LQ_Timer_Init_Internal(GPIO_TCP_t pin, uint32_t period, LQ_Timer_Callback_t callback)
*  功能说明：内部函数：初始化高精度定时器中断（1MHz，32位）
*  参数说明：pin：定时器通道（必须使用Group #2的32位定时器）
*             period：计数值（对应us时间）
*             callback：定时中断回调函数
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 时钟频率：1MHz (80MHz / 80 = 1MHz)
  - 分辨率：1us
  - 最大定时：0xffffffff = 4294967295us ≈ 71.58分钟
  - 必须使用Group #2的32位定时器（TCPWM0 Group #2）TCPWM0_GRP2
*************************************************************************/
static void LQ_Timer_Init_Internal(tcpwm0_grp2_ch_t chl, uint32_t period, LQ_Timer_Callback_t callback)
{
   cy_stc_tcpwm_counter_config_t tcpwm2_counter_cfg = {0u};
   cy_stc_sysint_irq_t  tcpwm2_counter_irq_cfg;

  /*验证通道号*/
  if(chl >= TIMER_MAX_CALLBACKS) // 0-7
  {
    return; // 超出支持的通道数
  }

  timer_callbacks[chl] = callback;  /* 保存回调函数 */

  /*获取时钟和中断号 与分组和通道有关*/
  uint16_t PCLK_TCPWM_Num           = (uint16_t)PCLK_TCPWM0_CLOCKS512 + chl;
  uint16_t tcpwm2_interrupts_x_IRQn = (uint16_t)tcpwm_0_interrupts_512_IRQn + chl;
   /* 获取目标计数器通道 */
  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[2].CNT[chl]);

  if(TCPWMx_GRPx_CNTx_PWM->unCTRL.stcField.u1ENABLED) // 检查当前通道是否已被占用
  {
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    LQ_Debug_Printf(" TCPWM0_GRP[%d]_CNT[%d]Has been used !!! \r\n --> LQ_TMER.h-->GPIO_TCP_t [P%d_%d]\r\n",2,chl);
    return;  // 通道已启用，说明有重复使用，返回错误
  }
  Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); // CLK_HF2 enable
  /* Assign a programmable divider for TCPWM (1MHz) */
  Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)PCLK_TCPWM_Num, (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_TIMER_NUM);
  Cy_SysClk_PeriphSetDivider(
                             Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num),
                             (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE,
                             TCPWM_DIVIDER_TIMER_NUM,
                             TCPWM_DIVIDER_TIMER_VALUE
                            );
  Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num), (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_TIMER_NUM);

   /* 初始化TCPWM计数器配置 */
  {
    tcpwm2_counter_cfg.period             = period - 1;  // 32位周期
    tcpwm2_counter_cfg.clockPrescaler     = CY_TCPWM_PRESCALER_DIVBY_1;     // 1MHz时钟，不再分频
    tcpwm2_counter_cfg.runMode            = CY_TCPWM_COUNTER_CONTINUOUS;
    tcpwm2_counter_cfg.countDirection     = CY_TCPWM_COUNTER_COUNT_UP;
    tcpwm2_counter_cfg.compareOrCapture   = CY_TCPWM_COUNTER_MODE_COMPARE;
    tcpwm2_counter_cfg.interruptSources   = CY_TCPWM_INT_ON_TC;             // 启用周期匹配中断
    tcpwm2_counter_cfg.capture0InputMode  = CY_TCPWM_INPUT_LEVEL;
    tcpwm2_counter_cfg.reloadInputMode    = CY_TCPWM_INPUT_LEVEL;
    tcpwm2_counter_cfg.startInputMode     = CY_TCPWM_INPUT_LEVEL;
    tcpwm2_counter_cfg.stopInputMode      = CY_TCPWM_INPUT_LEVEL;
    tcpwm2_counter_cfg.capture1InputMode  = CY_TCPWM_INPUT_LEVEL;
    tcpwm2_counter_cfg.countInputMode     = CY_TCPWM_INPUT_LEVEL;
    tcpwm2_counter_cfg.countInput         = 1uL;
  }

  /* 定时器中断结构体配置 */
  {
    tcpwm2_counter_irq_cfg.sysIntSrc  = (cy_en_intr_t)tcpwm2_interrupts_x_IRQn;
    tcpwm2_counter_irq_cfg.intIdx     = CPUIntIdx3_IRQn;
    tcpwm2_counter_irq_cfg.isEnabled  = true;
  }

  Cy_SysInt_InitIRQ(&tcpwm2_counter_irq_cfg);
  Cy_SysInt_SetSystemIrqVector(tcpwm2_counter_irq_cfg.sysIntSrc, Timer32_Handler);
  /* Set the Interrupt Priority & Enable the Interrupt */
   NVIC_SetPriority(CPUIntIdx3_IRQn, 3u);  // 优先级3（默认）
   NVIC_ClearPendingIRQ(CPUIntIdx3_IRQn);
   NVIC_EnableIRQ(CPUIntIdx3_IRQn);

  /* Initialize TCPWM as Timer/Counter & Enable */
  Cy_Tcpwm_Counter_Init(TCPWMx_GRPx_CNTx_PWM, &tcpwm2_counter_cfg);
  Cy_Tcpwm_Counter_Enable(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_TriggerStart(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_Counter_SetTC_IntrMask(TCPWMx_GRPx_CNTx_PWM);
}

/*************************************************************************
*  函数名称：void Timer_Init_us(tcpwm0_grp2_ch_t chl, uint32_t us, LQ_Timer_Callback_t callback)
*  功能说明：初始化定时器并设置周期（微秒）
*  参数说明：pin：定时器通道（必须使用Group #2的32位定时器）
*             us：定时周期（微秒，范围：1us-4294967295us）
*             callback：定时中断回调函数
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 时钟频率：1MHz，1us = 1个计数
  - 使用32位定时器，最大定时约71分钟
  - 直接传入us时间，无需换算
  - 示例：Timer_Init_us(Timer32_CH0, 1000, MyCallback); // 1ms周期中断
*************************************************************************/
void Timer_Init_us(tcpwm0_grp2_ch_t chl, uint32_t us, LQ_Timer_Callback_t callback)
{
  LQ_Timer_Init_Internal(chl, us, callback);
}

/*************************************************************************
*  函数名称：void Timer_Init_ms(tcpwm0_grp2_ch_t chl, uint32_t ms, LQ_Timer_Callback_t callback)
*  功能说明：初始化定时器并设置周期（毫秒）
*  参数说明：pin：定时器通道（必须使用Group #2的32位定时器）
*             ms：定时周期（毫秒，范围：1ms-4294967ms）
*             callback：定时中断回调函数
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 基于us函数实现
  - 示例：Timer_Init_ms(Timer32_CH0, 500, MyCallback); // 500ms周期中断
*************************************************************************/
void Timer_Init_ms(tcpwm0_grp2_ch_t chl, uint32_t ms, LQ_Timer_Callback_t callback)
{
  // 1ms = 1000us
  Timer_Init_us(chl, ms * 1000u, callback);
}

/*************************************************************************
*  函数名称：void Timer_Init_cs(tcpwm0_grp2_ch_t chl, uint32_t cs, LQ_Timer_Callback_t callback)
*  功能说明：初始化定时器并设置周期（秒）
*  参数说明：pin：定时器通道（必须使用Group #2的32位定时器）
*             s：定时周期（秒，范围：1s-4294967s）
*             callback：定时中断回调函数
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 基于us函数实现
  - Timer_Init_cs(Timer32_CH0, 10, MyCallback); // 10秒周期中断
*************************************************************************/
void Timer_Init_cs(tcpwm0_grp2_ch_t chl, uint32_t cs, LQ_Timer_Callback_t callback)
{
  // 1s = 1000000us
  Timer_Init_us(chl, cs * 1000000u, callback);
}

/*************************************************************************
*  函数名称：void Timer_Set_Period_us(tcpwm0_grp2_ch_t chl, uint32_t us)
*  功能说明：动态修改定时周期（微秒）
*  参数说明：pin：定时器通道（必须使用Group #2的32位定时器）
*             us：新的定时周期（微秒，范围：1us-4294967295us）
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 定时器必须已经初始化
  - 可以在运行时动态修改周期
  - Timer_Set_Period_us(Timer32_CH0, 2000); // 修改为2ms周期
*************************************************************************/
void Timer_Set_Period_us(tcpwm0_grp2_ch_t chl, uint32_t us)
{
   volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[2].CNT[chl]);
  /*设置新的周期*/
  Cy_Tcpwm_Counter_SetPeriod(TCPWMx_GRPx_CNTx_PWM, us - 1);
}

/*************************************************************************
*  函数名称：void LQ_Timer_Start(GPIO_TCP_t pin)
*  功能说明：启动定时器
*  参数说明：pin：定时器通道
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 定时器必须已经初始化
*************************************************************************/
void Timer_Start(tcpwm0_grp2_ch_t chl)
{
  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[2].CNT[chl]);
  Cy_Tcpwm_TriggerStart(TCPWMx_GRPx_CNTx_PWM);
}

/*************************************************************************
*  函数名称：void LQ_Timer_Stop(GPIO_TCP_t pin)
*  功能说明：停止定时器
*  参数说明：pin：定时器通道
*  函数返回：无
*  修改时间：2026年3月18日
*  备    注：
  - 定时器可以随时停止
*************************************************************************/
void Timer_Stop(tcpwm0_grp2_ch_t chl)
{
  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[2].CNT[chl]);
  Cy_Tcpwm_TriggerStopOrKill(TCPWMx_GRPx_CNTx_PWM);
}

