/*
******************************************************************************
* @file    system_tviibe4m_cm0plus.c
* @brief   CM0+ 和 CM4 双核系统时钟配置与核心控制实现文件
* @author  北京龙邱智能科技有限公司 chiusir
* @version 8.0
* @date    2026.03.22
* @note    本文件实现双核系统时钟核心配置功能：
******************************************************************************
*/

#include <stdint.h>
#include <stdbool.h>
#include "cy_device_headers.h"
#include "cy_project.h"

/*============================================================================
 * 系统时钟配置核心参数
 * 说明：适配PSoC6系列MCU，支持ECO(16MHz)/IMO(8MHz)作为PLL输入源
 *============================================================================*/
// ECO振荡器就绪等待超时周期（防止死等）
#define ECO_TIMEOUT_CYCLES      (1000000UL)
// PLL锁相环锁定等待超时周期
#define PLL_TIMEOUT_CYCLES      (500000UL)

// 根据系统时钟选择宏，配置PLL输入源和分频参数
#if CY_SYSTEM_USE_CLOCK == CY_SYSTEM_USE_ECO
    // PLL输入源：外部晶体振荡器(ECO)
    #define CY_SYSTEM_PLL_INPUT_SOURCE       CY_SYSCLK_CLKPATH_IN_ECO
    /* PLL0 分频配置 (16MHz ECO → 160MHz输出)
     * 计算公式：PLL输出 = (输入频率 / REFDIV) * FEEDBACKDIV / OUTDIV
     * 16MHz / 2 * 40 / 2 = 160MHz
     */
    #define CY_SYSTEM_PLL0_CONFIG_REFDIV      (2UL)    // 参考分频
    #define CY_SYSTEM_PLL0_CONFIG_FEEDBACKDIV (40UL)   // 反馈分频（核心倍频）
    #define CY_SYSTEM_PLL0_CONFIG_OUTDIV      (2UL)    // 输出分频
    
#elif CY_SYSTEM_USE_CLOCK == CY_SYSTEM_USE_IMO
    // PLL输入源：内部主振荡器(IMO)
    #define CY_SYSTEM_PLL_INPUT_SOURCE       CY_SYSCLK_CLKPATH_IN_IMO
    /* PLL0 分频配置 (8MHz IMO → 160MHz输出)
     * 8MHz / 1 * 40 / 2 = 160MHz
     */
    #define CY_SYSTEM_PLL0_CONFIG_REFDIV      (1UL)
    #define CY_SYSTEM_PLL0_CONFIG_FEEDBACKDIV (40UL)
    #define CY_SYSTEM_PLL0_CONFIG_OUTDIV      (2UL)
#endif

// 核心电源控制寄存器解锁密钥（PSoC6系列固定值）
#define CY_SYS_PWR_CTL_KEY_OPEN  (0x05FAUL)

/*============================================================================
 * 全局系统时钟变量
 * 说明：适配CMSIS标准，供延时/外设驱动使用
 *============================================================================*/
uint32_t SystemCoreClock  = 160*1000*1000UL;  // 系统核心时钟初始值(160MHz)
uint32_t cy_delayFreqHz   = 0UL;              // 延时函数用频率(Hz)
uint32_t cy_delayFreqKhz  = 0UL;              // 延时函数用频率(KHz)
uint32_t cy_delayFreqMhz  = 0UL;              // 延时函数用频率(MHz)
uint32_t cy_delay32kMs    = 0UL;              // 32KHz时钟延时参数
 
/*============================================================================
 * 调试跟踪变量（volatile防止编译器优化，可通过调试器实时查看）
 *============================================================================*/
volatile uint32_t g_debug_step = 0;           // 初始化步骤标记
volatile uint32_t g_debug_eco_ok = 0;         // ECO振荡器就绪标志
volatile uint32_t g_debug_eco_ready = 0;      // ECO稳定标志
volatile uint32_t g_debug_pll0_locked = 0;    // PLL0锁定标志
volatile uint32_t g_debug_error_code = 0;     // 错误码：1=ECO_OK超时 2=ECO_READY超时 3=PLL锁定超时
volatile uint32_t g_debug_final_clock = 0;    // 最终配置的核心时钟频率

/*******************************************************************************
* Function Name: SystemInit_Config
****************************************************************************//**
*
* 系统时钟核心配置函数（可配置CM0+目标频率）
*
* \param targetFreq CM0+ 目标频率 (Hz)
*        - 160000000UL: 160MHz（不分频）
*        -  80000000UL:  80MHz（2分频）
* \note  CM4内核始终运行在160MHz，仅调整CM0+外设时钟分频
* \retval 无
*
*******************************************************************************/
void SystemInit_Config (uint32_t targetFreq)
{
    // 外设分频系数：0=不分频(160MHz) 1=2分频(80MHz)（寄存器值=分频系数-1）
    uint32_t periDiv;
    
    /* 1. 计算CM0+外设时钟分频系数 */
    if(targetFreq == 80000000UL)
    {
        periDiv = 1u;  // 配置为80MHz：寄存器值1 → 实际分频系数2
    }
    else
    {
        periDiv = 0u;  // 默认配置为160MHz：寄存器值0 → 实际分频系数1
        targetFreq = 160000000UL; // 强制修正为支持的频率
    }
    
    /* 2. 关闭看门狗（如果启用了关闭宏） */
#if defined(CY_SYSTEM_WDT_DISABLE)
    Cy_WDT_Disable();
#endif
    
    /* 3. 核心时钟配置（非PSVP模式下执行） */
#if (CY_USE_PSVP == 0u)
    uint32_t timeout;  // 超时计数器
      
    g_debug_step = 1;  // 标记步骤1：存储等待状态配置
    
    /* 配置存储访问等待状态（适配高频时钟）
     * 说明：FLASH/RAM在高频下需要添加等待周期，避免访问出错
     * SLOW_WS=1: 低速访问1个等待周期
     * FAST_WS=0: 高速访问0个等待周期
     */
    CPUSS->unROM_CTL.stcField.u2SLOW_WS = 1u;    // ROM低速访问等待周期
    CPUSS->unROM_CTL.stcField.u2FAST_WS = 0u;    // ROM高速访问等待周期
    CPUSS->unRAM0_CTL0.stcField.u2SLOW_WS = 1u;  // RAM0低速访问等待周期
    CPUSS->unRAM0_CTL0.stcField.u2FAST_WS = 0u;  // RAM0高速访问等待周期
    FLASHC->unFLASH_CTL.stcField.u4MAIN_WS = 1u; // FLASH主访问等待周期

    /* 配置低频时钟源为ILO0（32.768KHz内部低速振荡器）
     * 用途：RTC、看门狗、低功耗模式时钟源
     */
    SRSS->unCLK_SELECT.stcField.u3LFCLK_SEL = CY_SYSCLK_LFCLK_IN_ILO0;

    g_debug_step = 2;  // 标记步骤2：ECO振荡器配置（如果启用）

#if CY_SYSTEM_USE_CLOCK == CY_SYSTEM_USE_ECO
    /* ECO振荡器精细配置（16MHz晶体）
     * 说明：TRIM参数为振荡器校准值，需根据硬件调试优化
     * WDTRIM: 看门狗校准  ATRIM: 振幅校准
     * FTRIM: 频率校准    RTRIM: 电阻校准    GTRIM: 增益校准
     */
    SRSS->unCLK_ECO_CONFIG2.stcField.u3WDTRIM = 4u;
    SRSS->unCLK_ECO_CONFIG2.stcField.u4ATRIM  = 12u;
    SRSS->unCLK_ECO_CONFIG2.stcField.u2FTRIM  = 3u;
    SRSS->unCLK_ECO_CONFIG2.stcField.u2RTRIM  = 3u;
    SRSS->unCLK_ECO_CONFIG2.stcField.u3GTRIM  = 1u;

    // 使能ECO振荡器
    SRSS->unCLK_ECO_CONFIG.stcField.u1ECO_EN = 1ul;
    
    // 等待ECO振荡器就绪（ECO_OK置位）
    timeout = ECO_TIMEOUT_CYCLES;
    while(SRSS->unCLK_ECO_STATUS.stcField.u1ECO_OK == 0ul)
    {
        if(--timeout == 0) { g_debug_error_code = 1; while(1); } // 超时则标记错误并死等
    }
    g_debug_eco_ok = 1;  // 标记ECO_OK就绪
    
    // 等待ECO振荡器稳定（ECO_READY置位）
    timeout = ECO_TIMEOUT_CYCLES;
    while(SRSS->unCLK_ECO_STATUS.stcField.u1ECO_READY == 0ul)
    {
        if(--timeout == 0) { g_debug_error_code = 2; while(1); } // 超时则标记错误并死等
    }
    g_debug_eco_ready = 1;  // 标记ECO稳定就绪
#endif

    g_debug_step = 3;  // 标记步骤3：内核时钟分频配置

    /***********************************************************
     * 内核时钟分频配置
     * 关键说明：
     * - CM4 FAST时钟：始终160MHz（不分频），保证高性能
     * - CM0+ PERI时钟：根据参数配置（80/160MHz），适配外设波特率
     * - CM0+ SLOW时钟：始终160MHz（不分频）
     ***********************************************************/
    
    /* CM4 FAST 时钟: 160MHz (不分频) */
    CPUSS->unCM4_CLOCK_CTL.stcField.u8FAST_INT_DIV = 0u;
    
    /* CM0+ PERI 时钟: 根据目标频率配置分频 */
    CPUSS->unCM0_CLOCK_CTL.stcField.u8PERI_INT_DIV = periDiv;
    
    /* CM0+ SLOW 时钟: 160MHz (不分频) */
    CPUSS->unCM0_CLOCK_CTL.stcField.u8SLOW_INT_DIV = 0u;

    g_debug_step = 4;  // 标记步骤4：PLL0配置

    /***********************************************************
     * PLL0 核心配置（生成160MHz高频时钟）
     ***********************************************************/
    // 配置PLL0输入源（ECO/IMO）
    SRSS->unCLK_PATH_SELECT[1].stcField.u3PATH_MUX = CY_SYSTEM_PLL_INPUT_SOURCE;
    
    // 先关闭PLL0，确保配置生效
    SRSS->unCLK_PLL_CONFIG[0].stcField.u1ENABLE = 0ul;
    for(volatile int i = 0; i < 100; i++);  // 短延时，等待PLL关闭
    
    // 配置PLL0分频参数（参考顶部宏定义）
    SRSS->unCLK_PLL_CONFIG[0].stcField.u5REFERENCE_DIV     = CY_SYSTEM_PLL0_CONFIG_REFDIV; 
    SRSS->unCLK_PLL_CONFIG[0].stcField.u7FEEDBACK_DIV      = CY_SYSTEM_PLL0_CONFIG_FEEDBACKDIV; 
    SRSS->unCLK_PLL_CONFIG[0].stcField.u5OUTPUT_DIV        = CY_SYSTEM_PLL0_CONFIG_OUTDIV; 
    
    // 使能PLL0
    SRSS->unCLK_PLL_CONFIG[0].stcField.u1ENABLE = 1ul;
    
    // 等待PLL0锁定（超时则标记错误）
    timeout = PLL_TIMEOUT_CYCLES;
    while(SRSS->unCLK_PLL_STATUS[0].stcField.u1LOCKED == 0ul)
    {
        if(--timeout == 0)
        {
            g_debug_error_code = 3;  // 标记PLL锁定超时
            while(1);                // 死等，便于调试
        }
    }
    g_debug_pll0_locked = 1;  // 标记PLL0锁定成功

    g_debug_step = 5;  // 标记步骤5：时钟路径配置

    // 配置CLKPATH3为IMO（备用时钟源，防止主时钟异常）
    SRSS->unCLK_PATH_SELECT[3].stcField.u3PATH_MUX = CY_SYSCLK_CLKPATH_IN_IMO;
    
    /***********************************************************
     * HFCLK0 配置（系统主高频时钟）
     * 说明：HFCLK0为核心/外设提供时钟，配置为160MHz
     ***********************************************************/
    SRSS->unCLK_ROOT_SELECT[0].stcField.u4ROOT_MUX = CY_SYSCLK_HFCLK_IN_CLKPATH1;  // 选择PLL0输出作为源
    SRSS->unCLK_ROOT_SELECT[0].stcField.u2ROOT_DIV = 0u;                            // 不分频
    SRSS->unCLK_ROOT_SELECT[0].stcField.u1DIRECT_MUX = 1u;                          // 直接使用MUX输出
    SRSS->unCLK_ROOT_SELECT[0].stcField.u1ENABLE   = 1u;                            // 使能HFCLK0

    /* 使能ILO0振荡器（低频时钟源，供低功耗/看门狗使用）
     * 说明：ILO0需要解锁WDT才能配置
     */
    Cy_WDT_Unlock();                                 // 解锁WDT寄存器
    SRSS->unCLK_ILO0_CONFIG.stcField.u1ENABLE = 1;   // 使能ILO0
    SRSS->unCLK_ILO0_CONFIG.stcField.u1ILO0_BACKUP = 1ul; // 使能ILO0备份模式
    Cy_WDT_Lock();                                   // 锁定WDT寄存器

    g_debug_step = 6;  // 标记步骤6：配置完成
#endif

    /* 4. 更新系统时钟全局变量（供CMSIS标准函数使用） */
    SystemCoreClock = targetFreq;  // 更新核心时钟为目标频率
    
    // 更新延时函数频率参数
    cy_delayFreqHz   = SystemCoreClock;
    cy_delayFreqMhz  = ((cy_delayFreqHz + CY_DELAY_1M_MINUS_1_THRESHOLD) / CY_DELAY_1M_THRESHOLD);
    cy_delayFreqKhz  = (cy_delayFreqHz + CY_DELAY_1K_MINUS_1_THRESHOLD) / CY_DELAY_1K_THRESHOLD;
    cy_delay32kMs    = CY_DELAY_MS_OVERFLOW_THRESHOLD * cy_delayFreqKhz;
    
    // 记录最终配置的时钟频率（调试用）
    g_debug_final_clock = SystemCoreClock;
    g_debug_step = 7;  // 标记步骤7：初始化全部完成
   
    Cy_FlashInit(false);
}

/*******************************************************************************
* Function Name: SystemInit
****************************************************************************//**
*
* 系统初始化入口函数（供启动文件调用，CMSIS标准函数）
*
* \note  封装SystemInit_Config，使用默认频率160MHz
* \retval 无
*
*******************************************************************************/
void SystemInit (void)
{
  // 调用核心配置函数，配置为160MHz（原始配置）
  SystemInit_Config(160000000UL);
  /* Flash 初始化移到 main() 中，确保时钟完全稳定后再初始化
   * 避免在时钟切换过程中初始化 Flash 导致总线错误
   */
}

/*******************************************************************************
* Function Name: SystemCoreClockUpdate
****************************************************************************//**
*
* 更新系统核心时钟变量（CMSIS标准函数）
*
* \note  重新读取硬件寄存器，更新SystemCoreClock及延时参数
* \retval 无
*
*******************************************************************************/
void SystemCoreClockUpdate (void)
{
    // 初始化时钟频率参数结构体（包含所有振荡器默认频率）
    cy_stc_base_clk_freq_t freqInfo = 
    {
        .clk_imo_freq  = CY_CLK_IMO_FREQ_HZ,    // IMO默认频率(8MHz)
        .clk_ext_freq  = CY_CLK_EXT_FREQ_HZ,    // 外部时钟频率
        .clk_eco_freq  = CY_CLK_ECO_FREQ_HZ,    // ECO默认频率(16MHz)
        .clk_ilo0_freq = CY_CLK_HVILO0_FREQ_HZ, // ILO0默认频率(32.768KHz)
        .clk_ilo1_freq = CY_CLK_HVILO1_FREQ_HZ, // ILO1默认频率
        .clk_wco_freq  = CY_CLK_WCO_FREQ_HZ,    // WCO默认频率
    };

    cy_en_sysclk_status_t retVal;
    // 初始化频率参数
    retVal = Cy_SysClk_InitGetFreqParams(&freqInfo);
    CY_ASSERT(retVal == CY_SYSCLK_SUCCESS);  // 断言：参数初始化成功
    // 读取当前核心时钟频率
    retVal = Cy_SysClk_GetCoreFrequency(&SystemCoreClock);
    CY_ASSERT(retVal == CY_SYSCLK_SUCCESS);  // 断言：读取频率成功
    (void) retVal;  // 消除未使用变量警告
	
    // 更新延时函数频率参数
    cy_delayFreqHz   = SystemCoreClock;
    cy_delayFreqMhz  = ((cy_delayFreqHz + CY_DELAY_1M_MINUS_1_THRESHOLD) / CY_DELAY_1M_THRESHOLD);
    cy_delayFreqKhz  = (cy_delayFreqHz + CY_DELAY_1K_MINUS_1_THRESHOLD) / CY_DELAY_1K_THRESHOLD;
    cy_delay32kMs    = CY_DELAY_MS_OVERFLOW_THRESHOLD * cy_delayFreqKhz;
}

/*******************************************************************************
* 辅助函数：CM4内核电源管理
* 说明：控制CM4内核的使能/禁用/保留/复位，适配双核架构
*******************************************************************************/

/*******************************************************************************
* Function Name: Cy_SysGetApplCoreStatus
****************************************************************************//**
*
* 获取CM4应用内核电源状态
*
* \retval 电源状态值：0=关闭 1=启用 2=保留 3=复位
*
*******************************************************************************/
uint32_t Cy_SysGetApplCoreStatus(void)
{
    uint32_t regValue;
    // 读取CM4电源控制寄存器
    regValue = CPUSS->unCM4_PWR_CTL.u32Register;
    // 提取电源模式位（屏蔽其他位）
    regValue = (regValue >> CPUSS_CM4_PWR_CTL_PWR_MODE_Pos) & CPUSS_CM4_PWR_CTL_PWR_MODE_Msk;
    return (regValue);
}

/*******************************************************************************
* Function Name: Cy_SysEnableApplCore
****************************************************************************//**
*
* 使能CM4应用内核
*
* \param vectorTableOffset CM4中断向量表偏移地址
* \retval 无
*
*******************************************************************************/
void Cy_SysEnableApplCore(uint32_t vectorTableOffset)
{
    uint32_t cmStatus;
    uint32_t interruptState;  // 中断状态保存变量
    un_CPUSS_CM4_PWR_CTL_t tPwrCtl;  // 电源控制寄存器结构体

    interruptState = Cy_SaveIRQ();  // 关闭全局中断，防止配置被打断
    
    // 读取当前CM4状态
    cmStatus = Cy_SysGetApplCoreStatus();
    if(cmStatus == CY_SYS_CM_STATUS_ENABLED)
    {
        // 已启用，无需操作
    }
    else
    {
        // 设置CM4中断向量表基地址
        CPUSS->unCM4_VECTOR_TABLE_BASE.u32Register = vectorTableOffset;
    
        // 配置电源控制寄存器（需解锁密钥）
        tPwrCtl.stcField.u16VECTKEYSTAT = CY_SYS_PWR_CTL_KEY_OPEN;  // 解锁密钥
        tPwrCtl.stcField.u2PWR_MODE = CY_SYS_CM_STATUS_ENABLED;      // 启用CM4
        CPUSS->unCM4_PWR_CTL.u32Register = tPwrCtl.u32Register;
    }
    
    Cy_RestoreIRQ(interruptState);  // 恢复全局中断
}

/*******************************************************************************
* Function Name: Cy_SysDisableApplCore
****************************************************************************//**
*
* 禁用CM4应用内核
*
* \retval 无
*
*******************************************************************************/
void Cy_SysDisableApplCore(void)
{
    un_CPUSS_CM4_PWR_CTL_t tPwrCtl;
    // 配置电源控制寄存器：解锁+禁用CM4
    tPwrCtl.stcField.u16VECTKEYSTAT = CY_SYS_PWR_CTL_KEY_OPEN;
    tPwrCtl.stcField.u2PWR_MODE = CY_SYS_CM_STATUS_OFF;
    CPUSS->unCM4_PWR_CTL.u32Register = tPwrCtl.u32Register;  
}

/*******************************************************************************
* Function Name: Cy_SysRetainApplCore
****************************************************************************//**
*
* 保留CM4应用内核（低功耗模式，保留寄存器/内存）
*
* \retval 无
*
*******************************************************************************/
void Cy_SysRetainApplCore(void)
{
    uint32_t cmStatus;
    uint32_t  interruptState;
    un_CPUSS_CM4_PWR_CTL_t tPwrCtl;

    interruptState = Cy_SaveIRQ();  // 关闭全局中断
    // 读取当前CM4状态
    cmStatus = Cy_SysGetApplCoreStatus();
    if(cmStatus == CY_SYS_CM_STATUS_ENABLED)
    {
        // 配置为保留模式
        tPwrCtl.stcField.u16VECTKEYSTAT = CY_SYS_PWR_CTL_KEY_OPEN;
        tPwrCtl.stcField.u2PWR_MODE = CY_SYS_CM_STATUS_RETAINED;
        CPUSS->unCM4_PWR_CTL.u32Register = tPwrCtl.u32Register;
    }
    Cy_RestoreIRQ(interruptState);  // 恢复全局中断
}

/*******************************************************************************
* Function Name: Cy_SysResetApplCore
****************************************************************************//**
*
* 复位CM4应用内核
*
* \retval 无
*
*******************************************************************************/
void Cy_SysResetApplCore(void)
{
    un_CPUSS_CM4_PWR_CTL_t tPwrCtl;
    // 配置电源控制寄存器：解锁+复位CM4
    tPwrCtl.stcField.u16VECTKEYSTAT = CY_SYS_PWR_CTL_KEY_OPEN;
    tPwrCtl.stcField.u2PWR_MODE = CY_SYS_CM_STATUS_RESET;
    CPUSS->unCM4_PWR_CTL.u32Register = tPwrCtl.u32Register;  
}