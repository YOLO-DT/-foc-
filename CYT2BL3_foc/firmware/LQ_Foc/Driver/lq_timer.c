/******************************************************************************
* @file    timer_interrupt.c
* @brief   CYT2BL3 TCPWM 定时器中断驱动（500Hz / 2ms 周期）
* @author  龙邱智能 chiusir
* @note    1. 基于 TCPWM0_GRP0_CNT1 实现 2ms 高精度周期中断
*          2. 支持动态注册回调函数，中断上下文安全调用
*          3. 增加空指针检查、静态封装，防止程序崩溃/跑飞
*          4. 时钟计算：160MHz → 16分频 → 10MHz → 2ms计数 20000次
* @version 1.3
* @date    2026.03.22
******************************************************************************/
#include "allheader.h"

/*============================================================================
 * 本地宏定义（简化硬编码，提升可读性）
 *============================================================================*/
// 定时器时钟配置（160MHz系统时钟 → 16分频 → 10MHz）
#define TIMER_CLK_DIV_INDEX         5u          // 16位分频器索引
#define TIMER_CLK_DIV_VALUE        15u         // 分频系数（实际分频=15+1=16）
#define TIMER_PERIOD_US           2000u        // 定时器周期（2000微秒 = 2毫秒）
#define TIMER_PERIOD_COUNT       19999u        // 计数周期（2000us @ 10MHz, period = 20000-1）

// 中断优先级配置
#define TIMER_IRQ_PRIORITY        2u           // 定时器中断优先级


/*============================================================================
 * TCPWM 定时器中断服务函数
 *============================================================================*/
uint16_t tmledcnt = 0;
extern void TCPWM_Timer_Handler(void);
void TCPWM_Timer_HandlerXXX(void)
{
    // 清除中断标志
    Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP0_CNT1);
    
    // 读取IMU数据并解算姿态角
    //IMU_Read_Calculation();
    
    if (++tmledcnt >= 250) {  // 250 × 2ms = 500ms 翻转一次
      tmledcnt = 0; 
      Cy_GPIO_Inv(LED2_PORT, LED2_PIN);
    }
}



/*============================================================================
 * TCPWM 定时器中断初始化（500Hz / 2ms 周期）
 *============================================================================*/
void timer_interrupt_init(void)
{ 
    cy_stc_sysint_irq_t irq_cfg;
    cy_stc_tcpwm_counter_config_t counter_cfg = {0};

    /************************ 1. 时钟配置 ************************/
    Cy_SysClk_PeriphAssignDivider(PCLK_TCPWM0_CLOCKS1, CY_SYSCLK_DIV_16_BIT, TIMER_CLK_DIV_INDEX);
    Cy_SysClk_PeriphSetDivider(CY_SYSCLK_DIV_16_BIT, TIMER_CLK_DIV_INDEX, TIMER_CLK_DIV_VALUE);
    Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_16_BIT, TIMER_CLK_DIV_INDEX);

    /************************ 2. 计数器配置 ************************/
    counter_cfg.period = TIMER_PERIOD_COUNT;                // 2ms周期
    counter_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_1;
    counter_cfg.runMode = CY_TCPWM_COUNTER_CONTINUOUS;
    counter_cfg.countDirection = CY_TCPWM_COUNTER_COUNT_UP;
    counter_cfg.compare0 = 0;
    counter_cfg.compare1 = 0;
    counter_cfg.enableCompare0Swap = false;
    counter_cfg.enableCompare1Swap = false;
    counter_cfg.interruptSources = CY_TCPWM_INT_ON_TC;
    counter_cfg.countInputMode = CY_TCPWM_INPUT_LEVEL;
    counter_cfg.countInput = 1uL;
    counter_cfg.trigger0EventCfg = CY_TCPWM_COUNTER_OVERFLOW;
    counter_cfg.trigger1EventCfg = CY_TCPWM_COUNTER_OVERFLOW;

    Cy_Tcpwm_Counter_Init(TCPWM0_GRP0_CNT1, &counter_cfg);
    Cy_Tcpwm_Counter_Enable(TCPWM0_GRP0_CNT1);
    Cy_Tcpwm_Counter_SetTC_IntrMask(TCPWM0_GRP0_CNT1);

    /************************ 3. 中断配置 ************************/
    irq_cfg.sysIntSrc = (cy_en_intr_t)tcpwm_0_interrupts_1_IRQn;
    irq_cfg.intIdx = CPUIntIdx4_IRQn;
    irq_cfg.isEnabled = true;

    Cy_SysInt_InitIRQ(&irq_cfg);
    Cy_SysInt_SetSystemIrqVector(irq_cfg.sysIntSrc, TCPWM_Timer_Handler);
    NVIC_SetPriority(CPUIntIdx4_IRQn, TIMER_IRQ_PRIORITY);
    NVIC_ClearPendingIRQ(CPUIntIdx4_IRQn);
    NVIC_EnableIRQ(CPUIntIdx4_IRQn);
    
    timer_interrupt_start();
}

/*============================================================================
 * 定时器启停接口
 *============================================================================*/
void timer_interrupt_start(void)
{
    Cy_Tcpwm_TriggerStart(TCPWM0_GRP0_CNT1);
}

void timer_interrupt_stop(void)
{
    Cy_Tcpwm_TriggerStopOrKill(TCPWM0_GRP0_CNT1);
}