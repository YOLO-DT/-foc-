/*******************************************************************************
 * @file                Config.c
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

/** CYT4BB7CEE SCB模块列举 详见头文件 cyt4bbcee.h **/
volatile stc_SCB_t *SCB_x[11] =
{
    SCB0, SCB1, SCB2, SCB3, SCB4, SCB5, SCB6, SCB7, SCB8, SCB9, SCB10
};

/**
 * SCB模块时钟源列举 11个SCB模块，每个SCB模块时钟源或分频器编号列举如下
 * 防止不同SCB之间用相同的SCB时钟分屏器，导致重复配置
 * 注意，每个SCB仅可配置一种功能吗，如SCB0配置为UART0后，SCB0将被UART0独占
 * 因次不能重复配置为其他功能，如SPI0
 */
uint8_t SCBx_Clk[11] =
{
  0ul, 1ul, 2ul, 3ul, 4ul, 5ul, 6ul, 7ul, 8ul, 9ul, 10ul
};


/*************************************************************************
*  函数名称：Sys_core_init
*  功能说明：初始化CPU核心配置
*  参数说明：无
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：包括系统时钟初始化、中断使能、多核启动等
*************************************************************************/
void Sys_core_init(void)
{
    SystemInit();    /* 多核系统时钟配置初始化配置 */
    __enable_irq();  /* 使能全局中断               */

#if defined(CY_CORE_CM0)
    Cy_SysEnableApplCore(CORE_CM7_0, CY_CORTEX_M7_0_APPL_ADDR);/* 启动M7_0核心 */
    Cy_SysEnableApplCore(CORE_CM7_1, CY_CORTEX_M7_1_APPL_ADDR);/* 启动M7_1核心 */

#elif (defined(CY_CORE_CM7_0) || defined(CY_CORE_CM7_1))
    Cy_Cpu_CorePeriDividerSet(0);       /* 设置CPU外设时钟分频0 不分频 */
    Cy_Cpu_CoreSlowClkDividerSet(0);    /* 设置CPU慢速时钟分频0 不分频 */

#endif
    LQ_UART_Init_Config(Debug_UART_RX, Debug_UART_TX, Debug_UART_rate,NULL); // 绑定LQ_Debug_Printf
    delay_ms(1);
}

/*************************************************************************
 * 函数名称：limit_int16
 * 功能说明：限制int16_t类型变量在指定范围内
 * 参数说明：value - 待限制的值
 *         min - 最小值
 *        max - 最大值
 * 函数返回：限制后的值
 ************************************************************************/
int16_t limit_int16(int16_t value, int16_t min, int16_t max)
{
    if (value > max) return max;
    else if (value < min) return min;
    else return value;
}
int32_t limit_int32(int32_t value, int32_t min, int32_t max)
{
    if (value > max) return max;
    else if (value < min) return min;
    else return value;
}
