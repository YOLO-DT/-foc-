/******************************************************************************
* @file    sys_tick.c
* @brief   CYT2BL3 FOC 控制系统时基驱动（SysTick + 延时函数）
* @author  龙邱智能
* @note    1. 适配FOC控制环路（主环/速度环/位置环）周期初始化与时基更新
*          2. 提供us/ms/s级阻塞延时函数，支持整数/浮点型秒级延时
*          3. 增加参数合法性检查、溢出保护，防止异常输入导致程序崩溃
*          4. 基于Cypress官方SysTick库实现，160MHz内核时钟下精度±1us
* @version 1.2
* @date    2026.03.22
******************************************************************************/
#include "allheader.h"

/*============================================================================
 * 函数实现（按功能分类）
 *============================================================================*/

/**
 * @brief FOC专用SysTick初始化函数
 * @note  初始化FOC各控制环路的周期和计数阈值，默认值适配20kHz PWM：
 *        - 主控制周期 ts = 1/主频率（默认20kHz → 50us）
 *        - 速度环周期 = 1/速度环频率（默认1kHz → 1ms），计数阈值=主频率/速度环频率
 *        - 位置环周期 = 1/位置环频率（默认100Hz → 10ms），计数阈值=主频率/位置环频率
 * @param  无
 * @retval 无
 * @attention 1. 调用前需确保foc.timing结构体已定义
 *            2. 自动修复0值频率（避免除零错误）
 */
void foc_sys_tick_init(void)
{
    /************************ 安全检查：修复0值频率（防止除零） ************************/
    if (foc.timing.freq == 0)
    {
        foc.timing.freq = 20000;  // 默认FOC主频率20kHz（匹配常见PWM频率）
    }
    if (foc.timing.speed_loop_freq == 0)
    {
        foc.timing.speed_loop_freq = 1000;  // 默认速度环频率1kHz
    }
    if (foc.timing.angle_loop_freq == 0)
    {
        foc.timing.angle_loop_freq = 100;   // 默认位置环频率100Hz
    }

    /************************ 计算各环路周期与计数阈值 ************************/
    // 主控制周期（单位：秒）
    foc.timing.ts = 1.0f / (float)foc.timing.freq;

    // 速度环周期（秒） + 计数阈值（主环计数多少次触发一次速度环）
    foc.timing.speed_loop_ts = 1.0f / (float)foc.timing.speed_loop_freq;
    foc.timing.speed_loop_cnt = foc.timing.freq / foc.timing.speed_loop_freq;

    // 位置环周期（秒） + 计数阈值（主环计数多少次触发一次位置环）
    foc.timing.angle_loop_ts = 1.0f / (float)foc.timing.angle_loop_freq;
    foc.timing.angle_loop_cnt = foc.timing.freq / foc.timing.angle_loop_freq;

    /************************ 初始化超时/时间戳参数 ************************/
    foc.timing.comm_timeout_time = 0.0f;  // 通信超时计时清零
    foc.timing.timestamp = 0;             // 系统时间戳清零（单位：主控制周期）
    foc.timing.time_s = 0.0f;             // 累计运行时间清零（单位：秒）
}

/**
 * @brief SysTick时基更新函数
 * @note  需在SysTick中断服务函数中调用（建议与FOC主环同频率）：
 *        - 原子操作更新时间戳，防止多线程/中断冲突
 *        - 累计运行时间 = 时间戳 × 主控制周期（ts）
 *        - 通信超时计时同步累加
 * @param  无
 * @retval 无
 * @warning 1. 禁止在非中断上下文调用，否则时基计算错误
 *          2. 中断关闭时间极短（仅3条赋值指令），不影响系统响应
 */
void foc_sys_tick_update(void)
{
    // 原子操作：关闭全局中断 → 更新参数 → 开启全局中断
    __disable_irq();
    foc.timing.timestamp++;                  // 系统时间戳+1（主控制周期为单位）
    foc.timing.time_s += foc.timing.ts;      // 累计运行时间（秒）
    foc.timing.comm_timeout_time += foc.timing.ts; // 通信超时计时（秒）
    __enable_irq();
}

/**
 * @brief 微秒级阻塞延时函数
 * @note  基于Cypress官方Cy_SysTick_DelayInUs实现，特性：
 *        - 160MHz内核时钟下精度±1us，支持最大延时4294967295us（约71分钟）
 *        - 底层为忙等延时，阻塞CPU直至延时完成
 * @param  us: 延时时间（微秒），范围：1 ~ 0xFFFFFFFF
 * @retval 无
 */
void sys_time_delay_us(uint32_t us)
{
    // 参数合法性检查：0值直接返回，避免库函数异常
    if (us == 0)
    {
        return;
    }
    Cy_SysTick_DelayInUs(us);
}  

/**
 * @brief 毫秒级阻塞延时函数（底层实现）
 * @note  封装us级延时，1ms=1000us，为上层函数提供基础ms延时能力
 * @param  ms: 延时时间（毫秒），范围：1 ~ 4294967
 * @retval 无
 * @warning 避免ms过大导致1000*ms溢出（最大支持4294967ms≈71分钟）
 */
void delayms(uint32_t ms)
{
    if (ms == 0)
    { 
        return;
    }
    // 溢出保护：1000 * ms 不超过uint32_t最大值
    if (ms > 0xFFFFFFFF / 1000)
    {
        ms = 0xFFFFFFFF / 1000;
    }
    Cy_SysTick_DelayInUs(ms * 1000);
}

/**
 * @brief 毫秒级阻塞延时函数（上层接口）
 * @note  适配传统ms延时接口，底层调用delayms实现，参数范围与delayms一致
 * @param  ms: 延时时间（毫秒），范围：1 ~ 4294967
 * @retval 无
 */
void sys_time_delay_ms(uint32_t ms)
{
    if (ms == 0)
    {
        return;
    }
    delayms(ms);
}

/**
 * @brief 秒级阻塞延时函数（整数型）
 * @note  基于ms级延时实现，1秒=1000毫秒，适用于长延时场景
 * @param  s: 延时时间（秒），范围：1 ~ 4294
 * @retval 无
 * @warning 最大支持4294秒（约71分钟），超过则自动截断至最大值
 */
void sys_time_delay_s(uint32_t s)
{
    if (s == 0)
    {
        return;
    }
    // 双重溢出保护：先检查s，再检查1000*s
    uint32_t max_s = 0xFFFFFFFF / 1000; // 最大支持的秒数
    if (s > max_s)
    {
        s = max_s;
    }
    delayms(1000 * s);
}

/**
 * @brief 秒级阻塞延时函数（浮点型）
 * @note  支持小数秒级延时，转换为us级实现（1秒=1000000us）：
 *        - 0.1f = 100ms = 100000us，0.001f = 1ms = 1000us
 *        - 精度受Cy_SysTick_DelayInUs限制（±1us）
 * @param  s: 延时时间（秒），范围：0.000001 ~ 4294.967295
 * @retval 无
 * @example
 *          sys_time_delay(0.5f);  // 延时500ms
 *          sys_time_delay(2.3f);  // 延时2.3秒
 */
void sys_time_delay(float s) 
{
    // 参数合法性检查：负数/0/超出范围直接返回
    if (s <= 0.0f || s > 4294.967295f)
    {
        return;
    }

    // 转换为us数，强制类型转换前做范围限制
    uint32_t delay_us = (uint32_t)(s * 1000000.0f);
    Cy_SysTick_DelayInUs(delay_us);
}