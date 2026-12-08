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

#ifndef __SYS_TICK_H__
#define __SYS_TICK_H__

#include "allheader.h"

/* ============================ 函数声明 ============================ */

/**
 * @brief 微秒级阻塞延时函数
 * @note  基于SysTick定时器实现，精度由内核时钟决定（160MHz下误差<1us）
 * @param  us: 延时时间（微秒），范围：1 ~ 0xFFFFFFFF
 * @retval 无
 * @warning 延时时间过长（如>1s）建议使用ms/s级函数，避免参数溢出
 */
void sys_time_delay_us(uint32_t us);

/**
 * @brief 毫秒级阻塞延时函数
 * @note  底层调用us级延时，封装为ms单位，便于使用
 * @param  ms: 延时时间（毫秒），范围：1 ~ 0xFFFFFFFF
 * @retval 无
 */
void sys_time_delay_ms(uint32_t ms);
void delayms(uint32_t ms);
/**
 * @brief 秒级阻塞延时函数（整数型）
 * @note  适用于长延时场景，1s = 1000ms = 1000000us
 * @param  s: 延时时间（秒），范围：1 ~ 0xFFFFFFFF
 * @retval 无
 */
void sys_time_delay_s(uint32_t s);

/**
 * @brief 秒级阻塞延时函数（浮点型）
 * @note  支持小数秒级延时（如0.5s=500ms），适配高精度延时需求
 * @param  s: 延时时间（秒），范围：0.000001 ~ 4294967.295
 * @retval 无
 * @example 
 *          sys_time_delay(0.1f);  // 延时100ms
 *          sys_time_delay(1.5f);  // 延时1.5秒
 */
void sys_time_delay(float s);

/**
 * @brief FOC专用SysTick初始化函数
 * @note  1. 配置SysTick定时器时钟源（内核时钟/8可选）
 *        2. 设置SysTick中断周期（建议1ms，适配FOC控制周期）
 *        3. 使能SysTick定时器和中断
 * @param  无
 * @retval 无
 * @attention 必须在系统启动后、使用延时/时基函数前调用
 */
void foc_sys_tick_init(void);

/**
 * @brief SysTick时基更新函数
 * @note  需在SysTick中断服务函数中调用，用于维护系统时间戳
 *        （如累计运行时间、FOC控制周期计时）
 * @param  无
 * @retval 无
 * @attention 禁止在非中断上下文调用，避免时基错乱
 */
void foc_sys_tick_update(void);

#endif // __SYS_TICK_H__