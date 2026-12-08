/******************************************************************************
* @file    sys_tick.c
* @brief   CYT2BL3 FOC 系统定时器 SysTick + 延时函数
* @author  龙邱科技
* @note    1. FOC控制周期/速度环/角度环等定时任务
*          2. 支持us/ms/s级延时，提供精确/阻塞/非阻塞延时
*          3. 基于系统滴答定时器实现，不占用外设资源
*          4. 基于Cypress PDL SysTick，160MHz主频下最小1us
* @version 1.2
* @date    2026.03.22
******************************************************************************/
#include "allheader.h"

/*============================================================================
 * 系统定时器初始化及延时函数
 *============================================================================*/

/**
 * @brief FOC系统SysTick初始化函数
 * @note  初始化FOC控制周期定时器，配置为20kHz PWM周期
 *        - 控制周期 ts = 1/控制频率，20kHz -> 50us
 *        - 速度环周期 = 1/速度环频率，1kHz -> 1ms，分频系数=控制频率/速度环频率
 *        - 角度环周期 = 1/角度环频率，100Hz -> 10ms，分频系数=控制频率/角度环频率
 * @param  无
 * @retval 无
 * @attention 1. 初始化前需确保foc.timing结构体已清零
 *            2. 如果频率为0则使用默认值
 */
void foc_sys_tick_init(void)
{
    /************************ 如果频率为0则使用默认值 ************************/
    if (foc.timing.freq == 0)
    {
        foc.timing.freq = 20000;  // 默认FOC控制频率20kHz，与PWM频率一致
    }
    if (foc.timing.speed_loop_freq == 0)
    {
        foc.timing.speed_loop_freq = 1000;  // 默认速度环频率1kHz
    }
    if (foc.timing.angle_loop_freq == 0)
    {
        foc.timing.angle_loop_freq = 100;   // 默认角度环频率100Hz
    }

    /************************ 计算控制周期和分频系数 ************************/
    // 控制周期 = 1/控制频率
    foc.timing.ts = 1.0f / (float)foc.timing.freq;

    // 速度环周期 = 1/速度环频率，分频系数 = 控制频率/速度环频率
    foc.timing.speed_loop_ts = 1.0f / (float)foc.timing.speed_loop_freq;
    foc.timing.speed_loop_cnt = foc.timing.freq / foc.timing.speed_loop_freq;

    // 角度环周期 = 1/角度环频率，分频系数 = 控制频率/角度环频率
    foc.timing.angle_loop_ts = 1.0f / (float)foc.timing.angle_loop_freq;
    foc.timing.angle_loop_cnt = foc.timing.freq / foc.timing.angle_loop_freq;

    /************************ 初始化通信超时和时间戳 ************************/
    foc.timing.comm_timeout_time = 0.0f;  // 通信超时计时清零
    foc.timing.timestamp = 0;             // 系统时间戳清零，用于计时
    foc.timing.time_s = 0.0f;             // 当前时间清零，用于计时
}

/**
 * @brief SysTick中断服务函数
 * @note  在SysTick中断中调用，更新FOC系统时间
 *        - 系统时间戳递增，用于计时/超时判断
 *        - 当前时间累加 = 时间戳 * 控制周期ts
 *        - 通信超时计时累加
 * @param  无
 * @retval 无
 * @warning 1. 该函数需在SysTick中断服务程序中调用
 *          2. 使用临界区保护，防止中断嵌套导致时间戳错误
 */
void foc_sys_tick_update(void)
{
    // 进入临界区，禁止中断，防止时间更新被中断打断
    __disable_irq();
    foc.timing.timestamp++;                  // 系统时间戳+1，单位控制周期
    foc.timing.time_s += foc.timing.ts;      // 当前时间累加控制周期
    foc.timing.comm_timeout_time += foc.timing.ts; // 通信超时计时累加控制周期
    __enable_irq();
}

/**
 * @brief 微秒级延时函数
 * @note  基于Cypress PDL的Cy_SysTick_DelayInUs实现
 *        - 160MHz主频下最小延时1us，最大延时4294967295us（约71分钟）
 *        - 阻塞式延时，占用CPU资源
 * @param  us: 延时时间，单位微秒，范围1 ~ 0xFFFFFFFF
 * @retval 无
 */
void sys_time_delay_us(uint32_t us)
{
    // 如果延时为0则直接返回
    if (us == 0)
    {
        return;
    }
    Cy_SysTick_DelayInUs(us);
}  

/**
 * @brief 毫秒级延时函数，基于微秒级延时实现
 * @note  将ms转换为us，1ms=1000us，然后调用微秒延时
 * @param  ms: 延时时间，单位毫秒，范围1 ~ 4294967
 * @retval 无
 * @warning 毫秒数乘以1000可能溢出，需限制最大4294967ms（约71分钟）
 */
void delayms(uint32_t ms)
{
    if (ms == 0)
    { 
        return;
    }
    // 防止1000 * ms 溢出uint32_t范围
    if (ms > 0xFFFFFFFF / 1000)
    {
        ms = 0xFFFFFFFF / 1000;
    }
    Cy_SysTick_DelayInUs(ms * 1000);
}

/**
 * @brief 毫秒级延时函数，基于delayms实现
 * @note  直接调用delayms，保持接口统一
 * @param  ms: 延时时间，单位毫秒，范围1 ~ 4294967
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
 * @brief 秒级延时函数
 * @note  将秒转换为毫秒，1秒=1000毫秒，然后调用delayms
 * @param  s: 延时时间，单位秒，范围1 ~ 4294
 * @retval 无
 * @warning 最大延时4294秒（约71分钟），超过则截断
 */
void sys_time_delay_s(uint32_t s)
{
    if (s == 0)
    {
        return;
    }
    // 计算最大秒数，防止1000*s溢出
    uint32_t max_s = 0xFFFFFFFF / 1000; // 最大秒数限制
    if (s > max_s)
    {
        s = max_s;
    }
    delayms(1000 * s);
}

/**
 * @brief 秒级延时函数（浮点参数）
 * @note  精确到微秒的延时，支持浮点秒数
 *        - 0.1f = 100ms = 100000us，0.001f = 1ms = 1000us
 *        - 基于Cy_SysTick_DelayInUs实现，最小1us
 * @param  s: 延时时间，单位秒，范围0.000001 ~ 4294.967295
 * @retval 无
 * @example
 *          sys_time_delay(0.5f);  // 延时500ms
 *          sys_time_delay(2.3f);  // 延时2.3秒
 */
void sys_time_delay(float s) 
{
    // 如果延时小于等于0或超过最大值则直接返回
    if (s <= 0.0f || s > 4294.967295f)
    {
        return;
    }

    // 转换为微秒并转换为无符号整数
    uint32_t delay_us = (uint32_t)(s * 1000000.0f);
    Cy_SysTick_DelayInUs(delay_us);
}