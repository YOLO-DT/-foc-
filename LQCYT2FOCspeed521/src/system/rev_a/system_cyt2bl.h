/*
******************************************************************************
* @file    system_cyt2bl.h
* @brief   CY_T2BL 系列芯片系统配置头文件
* @author  北京龙邱智能科技有限公司 chiusir
* @version 1.1
* @date    2026.03.22
* @note    本文件为系统核心配置头文件，主要特性：
* @note    适配 CY_T2BL (TVIIBE4M) 系列芯片，支持 PSVP/非PSVP 双模式配置
* @note    关键修改：将时钟源从 ECO 改为 IMO 内部8MHz时钟，规避ECO硬件问题
* @note    定义系统时钟频率宏、核心状态宏、延迟函数宏等基础配置
* @note    提供 CM4 核心控制函数声明，支持双核系统开发
* @note    禁用 WDT 看门狗，注释掉 WCO 配置，简化系统初始化流程
******************************************************************************
*/

#ifndef SYSTEM_TVIIBE4M_H
#define SYSTEM_TVIIBE4M_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** 
 * @brief Cortex-M4 应用核心向量表起始地址
 * @note  默认使用链接器符号 __cm4_vector_base_linker_symbol 作为向量表基地址
 */
#ifndef CY_CORTEX_M4_APPL_ADDR
    extern char *  __cm4_vector_base_linker_symbol;
    #define CY_CORTEX_M4_APPL_ADDR      ((uint32_t) &__cm4_vector_base_linker_symbol)
#endif

/**
 * @brief 简单软件延迟宏
 * @param loop_till 延迟循环次数
 * @note   基于空循环的软件延迟，精度较低，仅用于简单延时场景
 */
#define DELAY(loop_till)     do { for( volatile uint32_t loop_cnt = 0; loop_cnt < loop_till; loop_cnt++); } while(0)

/**
 * @brief 基于SysTick的精准核心时钟周期延迟宏
 * @param cycle 要延迟的核心时钟周期数
 * @note   使用SysTick定时器实现精准延迟，延迟时间 = cycle / 核心时钟频率
 * @note   该宏会临时修改SysTick配置，使用后恢复为初始状态
 */
#define DELAY_CORE_CYCLE(cycle) {\
    SysTick->CTRL = 0;\
    SysTick->LOAD = cycle;\
    SysTick->VAL  = 0;\
    SysTick->CTRL = 5;\
    while((SysTick->CTRL & 0x00010000) == 0);\
    SysTick->CTRL = 0;\
}\

/**
* \addtogroup group_system_cfg_macros
* \{
*/

/**
 * @brief CM4 核心电源状态定义
 */
#define CY_SYS_CM_STATUS_OFF                    (0u)    // CM4 核心关闭
#define CY_SYS_CM_STATUS_RESET                  (1u)    // CM4 核心复位状态
#define CY_SYS_CM_STATUS_RETAINED               (2u)    // CM4 核心保留模式（数据保留，核心停止）
#define CY_SYS_CM_STATUS_ENABLED                (3u)    // CM4 核心使能运行

/*******************************************************************************
* System Clock Initialization - 系统时钟初始化参数
*******************************************************************************/
#if (CY_USE_PSVP == 1)
    /**
     * @brief PSVP模式下初始时钟频率配置 (Hz)
     * @note  PSVP (Production Silicon Validation Package) 模式为芯片测试模式
     */
    #define CY_INITIAL_TARGET_FAST_FREQ         ( 24000000UL)  // FAST时钟频率
    #define CY_INITIAL_TARGET_PERI_FREQ         ( 24000000UL)  // PERI时钟频率
    #define CY_INITIAL_TARGET_SLOW_FREQ         ( 24000000UL)  // SLOW时钟频率
    #define CY_CLK_ECO_FREQ_HZ                  ( 10000000UL)  // ECO外部晶振频率
    #define CY_CLK_IMO_FREQ_HZ                  ( 24000000UL)  // IMO内部晶振频率
    #define CY_CLK_WCO_FREQ_HZ                  (    32900UL)  // WCO低频晶振频率
#else
    /**
     * @brief 正常模式下初始时钟频率配置 (Hz)
     */
    #define CY_INITIAL_TARGET_FAST_FREQ         (160000000UL)  // FAST时钟频率 (160MHz)
    #define CY_INITIAL_TARGET_PERI_FREQ         ( 80000000UL)  // PERI时钟频率 (80MHz)
    #define CY_INITIAL_TARGET_SLOW_FREQ         ( 80000000UL)  // SLOW时钟频率 (80MHz)
    #define CY_CLK_ECO_FREQ_HZ                  ( 16000000UL)  // ECO外部晶振频率 (16MHz)
    #define CY_CLK_IMO_FREQ_HZ                  (  8000000UL)  // IMO内部晶振频率 (8MHz)
    #define CY_CLK_WCO_FREQ_HZ                  (    32768UL)  // WCO低频晶振频率 (32.768KHz)
#endif

/**
 * @brief 其他时钟源频率定义 (Hz)
 */
#define CY_CLK_HVILO0_FREQ_HZ                   (    32768UL)  // HVILO0低频内部振荡器 (32.768KHz)
#define CY_CLK_HVILO1_FREQ_HZ                   (    32768UL)  // HVILO1低频内部振荡器 (32.768KHz)
#define CY_CLK_EXT_FREQ_HZ                      (        0UL)  // 外部时钟源频率 (未使用)

/**
 * @brief 延迟函数相关阈值定义
 */
#define CY_DELAY_MS_OVERFLOW_THRESHOLD          (0x8000u)          // 毫秒延迟溢出阈值
#define CY_DELAY_1K_THRESHOLD                   (1000u)            // 1K计数阈值
#define CY_DELAY_1K_MINUS_1_THRESHOLD           (CY_DELAY_1K_THRESHOLD - 1u)  // 1K-1阈值
#define CY_DELAY_1M_THRESHOLD                   (1000000u)         // 1M计数阈值
#define CY_DELAY_1M_MINUS_1_THRESHOLD           (CY_DELAY_1M_THRESHOLD - 1u)  // 1M-1阈值

    
/************************User Configurable Macro Definitions - 用户可配置宏定义*******************/

/**
 * @brief 系统时钟源选择宏定义
 */
#define CY_SYSTEM_USE_IMO                       0   // 使用IMO内部时钟源
#define CY_SYSTEM_USE_EXT                       1   // 使用外部时钟源
#define CY_SYSTEM_USE_ECO                       2   // 使用ECO外部晶振

/*============================================================================
 * 关键修改：使用 IMO 内部时钟
 * 
 * 如果 ECO 不工作，改用 IMO 测试
 * 测试成功后再改回 CY_SYSTEM_USE_ECO
 *============================================================================*/
// 原配置：#define CY_SYSTEM_USE_CLOCK                     CY_SYSTEM_USE_ECO
#define CY_SYSTEM_USE_CLOCK                     CY_SYSTEM_USE_IMO    // 改用 IMO 测试

// Definition whether WCO enabled or not
// #define CY_SYSTEM_WCO_ENABLE                    // 注释掉 WCO，禁用WCO低频晶振

// Definition of this macro disables the WDT (Enabled in SROM)
#define CY_SYSTEM_WDT_DISABLE                      // 禁用WDT看门狗（SROM中默认使能）

/** \} group_system_cfg_macros */

/**************************Definition of global variables - 全局变量声明**********************/

/**
 * @brief 系统核心时钟频率 (Hz)
 * @note  记录当前CM0+/CM4核心运行频率
 */
extern uint32_t SystemCoreClock;
extern uint32_t SystemCoreClock0;
/**
 * @brief 延迟函数频率参数
 * @note  用于CyDelay系列函数的频率校准
 */
extern uint32_t cy_delayFreqHz;   // 延迟频率(Hz)
extern uint32_t cy_delayFreqKhz;  // 延迟频率(KHz)
extern uint32_t cy_delayFreqMhz;  // 延迟频率(MHz)
extern uint32_t cy_delay32kMs;    // 32KHz毫秒延迟参数

/** \} group_system_cfg_data_structures */

/******************************Definition of global functions - 全局函数声明******************/

/**
 * @brief 初始化CM0+和CM4双核系统时钟
 * @param targetFreq 目标时钟频率 (Hz)
 * @note   支持160MHz/100MHz/80MHz等多频率配置
 */
extern void SystemInit_Config (uint32_t targetFreq);
extern void SystemInit (void);
extern void Cy_System_SetClockFreq(uint32_t targetFreq);
/**
 * @brief 保存当前中断状态
 * @return 保存的中断状态值
 * @note   用于临界区保护，与Cy_RestoreIRQ配合使用
 */
extern uint32_t Cy_SaveIRQ(void);

/**
 * @brief 恢复中断状态
 * @param saved 保存的中断状态值
 * @note   与Cy_SaveIRQ配合，恢复临界区前的中断状态
 */
extern void     Cy_RestoreIRQ(uint32_t saved);

/**
 * @brief 更新系统时钟相关的延迟函数参数
 * @note   同步SystemCoreClock与延迟参数，确保延迟函数精度
 */
extern void     SystemCoreClockUpdate (void);

/**
 * @brief 使能FPU浮点运算单元
 * @note   初始化FPU，支持浮点运算加速
 */
extern void     Cy_SystemInitFpuEnable(void);

/**
 * @brief 获取CM4应用核心的电源状态
 * @return CM4核心状态值 (CY_SYS_CM_STATUS_xxx)
 */
extern uint32_t Cy_SysGetApplCoreStatus(void);

/**
 * @brief 使能CM4应用核心
 * @param vectorTableOffset CM4中断向量表偏移地址
 */
extern void     Cy_SysEnableApplCore(uint32_t vectorTableOffset);

/**
 * @brief 禁用CM4应用核心
 */
extern void     Cy_SysDisableApplCore(void);

/**
 * @brief 将CM4应用核心设置为保留模式
 * @note   保留模式下CM4停止运行，但寄存器和RAM数据保留
 */
extern void     Cy_SysRetainApplCore(void);

/**
 * @brief 复位CM4应用核心
 * @note   复位后CM4从向量表起始地址重新运行
 */
extern void     Cy_SysResetApplCore(void);

/** \} group_system_cfg_functions */

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_TVIIBE4M_H */