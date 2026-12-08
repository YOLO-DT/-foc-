/*
******************************************************************************
* @file    system_tviibe4m_cm4.c
* @brief   CM4 核心系统初始化与时钟管理实现文件
* @author  北京龙邱智能科技有限公司 chiusir
* @version 1.0
* @date    2026.03.22
* @note    本文件为 CM4 核心专属系统配置实现，主要功能：
* @note    实现 CM4 核心系统初始化、时钟频率更新、FPU 浮点单元使能
* @note    读取硬件寄存器获取实际时钟频率，更新全局时钟变量
* @note    适配 CY_T2BL (TVIIBE4M) 系列芯片，兼容 IMO/ECO 时钟源配置
* @note    遵循 Cypress 官方驱动规范，包含必要的断言检查确保配置正确
* @note    支持 FPU 条件编译，仅在启用浮点运算时初始化 FPU
******************************************************************************
*/

#include <stdint.h>
#include <stdbool.h>
#include "cy_device_headers.h"
#include "cy_project.h"

/*============================================================================
 * FPU 配置宏定义
 *============================================================================*/
/**
 * @brief 使能 Cortex-M4 FPU (CP10/CP11 协处理器)
 * @note  SCB->CPACR 寄存器 20-23 位控制 FPU 访问权限
 * @note  0xF << 20 表示完全使能 CP10 和 CP11 协处理器
 */
#define SCB_CPACR_CP10_CP11_ENABLE      (0xFUL << 20u)

/*============================================================================
 * 全局变量定义
 *============================================================================*/
/** 
 * @brief CM4 核心快速时钟频率 (Hz)
 * @note  该变量保存 SysTick 定时器和处理器核心的时钟频率
 * @note  默认初始值为 160MHz，实际值会在 SystemCoreClockUpdate 中更新
 * @attention 调试器需要访问此变量来配置跟踪时钟速度，编译器请勿优化移除
 */
uint32_t SystemCoreClock  = 160000000UL; // 默认 160MHz

/**
 * @brief 延迟函数频率参数 (Hz)
 * @note  用于 CyDelay 系列延迟函数的频率校准
 */
uint32_t cy_delayFreqHz   = 0UL;    // 延迟频率(Hz)
uint32_t cy_delayFreqKhz  = 0UL;    // 延迟频率(KHz)
uint32_t cy_delayFreqMhz  = 0UL;    // 延迟频率(MHz)
uint32_t cy_delay32kMs    = 0UL;    // 32KHz 毫秒延迟参数

/*******************************************************************************
* Function Name: SystemInit
****************************************************************************//**
*
* CM4 核心系统初始化入口函数
*
* @param 无
* @return 无
* @note   该函数在系统启动时由启动文件调用，完成基础初始化
* @note   当前实现主要调用 SystemCoreClockUpdate 更新时钟频率参数
*******************************************************************************/
void SystemInit (void)
{
    // 更新系统时钟频率参数，同步硬件实际配置
    SystemCoreClockUpdate();
}

/*******************************************************************************
* Function Name: SystemCoreClockUpdate
****************************************************************************//**
*
* 更新系统时钟相关全局变量，同步硬件实际配置
*
* @param 无
* @return 无
* @note   读取硬件寄存器获取当前核心时钟频率，更新 SystemCoreClock
* @note   同步更新延迟函数所需的频率参数，确保延迟精度
* @note   包含断言检查，确保时钟配置获取操作成功
*******************************************************************************/
void SystemCoreClockUpdate (void)
{
    // 初始化时钟频率信息结构体，填入各时钟源基准频率
    cy_stc_base_clk_freq_t freqInfo = 
    {
        .clk_imo_freq  = CY_CLK_IMO_FREQ_HZ,  // IMO 内部晶振频率
        .clk_ext_freq  = CY_CLK_EXT_FREQ_HZ,  // 外部时钟源频率
        .clk_eco_freq  = CY_CLK_ECO_FREQ_HZ,  // ECO 外部晶振频率
        .clk_ilo0_freq = CY_CLK_HVILO0_FREQ_HZ,// HVILO0 低频振荡器频率
        .clk_ilo1_freq = CY_CLK_HVILO1_FREQ_HZ,// HVILO1 低频振荡器频率
        .clk_wco_freq  = CY_CLK_WCO_FREQ_HZ,  // WCO 低频晶振频率
    };

    cy_en_sysclk_status_t retVal;  // 时钟配置函数返回状态
    
    // 初始化时钟频率参数，为获取核心频率做准备
    retVal = Cy_SysClk_InitGetFreqParams(&freqInfo);
    CY_ASSERT(retVal == CY_SYSCLK_SUCCESS);  // 断言检查：初始化必须成功
    
    // 获取当前 CM4 核心实际运行频率，更新 SystemCoreClock
    retVal = Cy_SysClk_GetCoreFrequency(&SystemCoreClock);
    CY_ASSERT(retVal == CY_SYSCLK_SUCCESS);  // 断言检查：获取频率必须成功
    (void) retVal; // 避免 NDEBUG 模式下的"未使用变量"编译器警告
	
    // 更新延迟函数频率参数，确保延迟计算精度
    cy_delayFreqHz   = SystemCoreClock;
    cy_delayFreqMhz  = ((cy_delayFreqHz + CY_DELAY_1M_MINUS_1_THRESHOLD) / CY_DELAY_1M_THRESHOLD);
    cy_delayFreqKhz  = (cy_delayFreqHz + CY_DELAY_1K_MINUS_1_THRESHOLD) / CY_DELAY_1K_THRESHOLD;
    cy_delay32kMs    = CY_DELAY_MS_OVERFLOW_THRESHOLD * cy_delayFreqKhz;
}

/*******************************************************************************
* Function Name: Cy_SystemInitFpuEnable
****************************************************************************//**
*
* 使能 Cortex-M4 FPU (浮点运算单元)
*
* @param 无
* @return 无
* @note   该函数由启动文件调用，仅在启用 FPU 时生效
* @note   操作在临界区内完成，避免中断干扰
* @note   使能后执行 DSB/ISB 指令，确保配置立即生效
*******************************************************************************/
void Cy_SystemInitFpuEnable(void)
{
    #if defined (__FPU_USED) && (__FPU_USED == 1U)
        uint32_t  interruptState;  // 保存中断状态
        
        // 进入临界区，禁用中断
        interruptState = Cy_SaveIRQ();
        
        // 使能 CP10/CP11 协处理器 (FPU)
        SCB->CPACR |= SCB_CPACR_CP10_CP11_ENABLE;
        
        // 数据同步屏障，确保写操作完成
        __DSB();
        // 指令同步屏障，确保新配置生效
        __ISB();
        
        // 恢复中断状态，退出临界区
        Cy_RestoreIRQ(interruptState);
    #endif /* (__FPU_USED) && (__FPU_USED == 1U) */
}