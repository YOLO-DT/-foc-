/*
******************************************************************************
***
* @file    foc_pwm_adc.c
* @brief    FOC PWM中点触发ADC驱动
* @version 3.4
* @date    2026.03.27
* @IDE     IAR9.40.1
* @author  chiusir
******************************************************************************
*/

#ifndef FOC_FOC_PWM_ADC_H  // 修正头文件保护宏命名（原命名格式不规范）
#define FOC_FOC_PWM_ADC_H

#include "allheader.h"

// 外部变量声明
extern volatile int g_need_print;
extern uint32_t g_pwm_cnt_debug;
extern uint32_t g_pwm_period_debug;
extern uint16_t g_adc_u_debug;
extern uint16_t g_adc_w_debug;

extern volatile uint16_t g_adc_a_result;    // ADC A通道原始采样值（如相电流/电压）
extern volatile uint16_t g_adc_b_result;    // ADC B通道原始采样值（如相电流/电压）
extern volatile uint16_t g_adc_c_result;    // ADC C通道原始采样值（如电池电压）
extern volatile uint32_t g_system_tick_1ms; // 系统毫秒时钟
/*============================================================================
* 宏定义
*============================================================================*/
//Sample time (aperture) in ADC clock cycles.  Minimum is 1 (0 gives the same result as 1), minimum time
//needed for proper settling is at least 412ns, i.e.11clock cycles at the max frequency of 26.7MHz.
#define FOC_ADC_SAMPLE_TIME     9      // ADC采样时间（单位：ADC时钟周期理论上9个就够了，（9*50ns=450>412））


#define limitduty             0.8f     // PWM最大比例限幅,可以限制电流和输出功率，范围【0.3,1】


/**
 * @brief PWM定时器周期装载值
 * @note  计算依据：外围时钟(80MHz) / PWM频率(20kHz) =4000
 *        实际配置为4000，配合2分频实现20kHz输出，计数值范围0~4000
 */
#define PWM_TIMER_PERIOD               4000UL

// 为了保证采样在PWM中值，需要去掉触发ADC转化的等待时间，估计需要3.5us
// 中断延迟 (2-3μs) + 偏移 (1.875μs) = 总等待 3.875-4.875μs
// 远超 INA240 建立时间要求t=2-3μs
// 距 PWM 边沿仍有 20+μs，安全裕量充足	
#define PWM_TIMER_PERIOD_HALF_OFFSET          (uint16_t)(95)

/**
 * @brief PWM周期中点值
 * @note  PWM周期的1/2，用于触发ADC采样（中点采样法），值为2000
 */
#define PWM_TIMER_PERIOD_HALF          (uint16_t)(PWM_TIMER_PERIOD/2-PWM_TIMER_PERIOD_HALF_OFFSET)


/**
 * @brief PWM死区时间（TCPWM时钟周期数）
 * @note  配置为20个时钟周期，防止上下桥臂同时导通（直通）
 *        死区时间计算：20 / 160MHz = 125ns
 */
#define PWM_DEAD_TIME                  (uint16_t)(20)

/**
 * @brief FOC更新中断通道
 * @note  选择A相定时器通道更新中断作为FOC整体更新中断
 */
#define MOTOR_TCPWM_ISR_CHANNEL        (tcpwm_0_interrupts_50_IRQn)

/* ============================ TCPWM寄存器偏移 ============================ */
/**
 * @brief TR_OUT_SEL寄存器偏移地址
 * @note  TCPWM输出选择寄存器，基地址 + 0x0054
 */
#define TCPWM_TR_OUT_SEL_OFFSET        0x0054

/**
 * @brief TR_OUT_EN寄存器偏移地址
 * @note  TCPWM输出使能寄存器，基地址 + 0x0050（待硬件手册确认）
 */
#define TCPWM_TR_OUT_EN_OFFSET         0x0050

/* ============================ 电机三相GPIO引脚配置 ============================ */
#define MOTOR_A_PORT_H          (GPIO_PRT14)                         // A相上桥控制引脚端口
#define MOTOR_A_PIN_H           (0)                                    // A相上桥控制引脚号
#define MOTOR_A_PIN_HSIOM_H     (P14_0_TCPWM0_LINE48)                // A相上桥引脚复用功能

#define MOTOR_A_PORT_L          (GPIO_PRT14)                         // A相下桥控制引脚端口
#define MOTOR_A_PIN_L           (1)                                    // A相下桥控制引脚号
#define MOTOR_A_PIN_HSIOM_L     (P14_1_TCPWM0_LINE_COMPL48)          // A相下桥引脚复用功能
 

#define MOTOR_B_PORT_H          (GPIO_PRT18)                         // B相上桥控制引脚端口
#define MOTOR_B_PIN_H           (4)                                   // B相上桥控制引脚号
#define MOTOR_B_PIN_HSIOM_H     (P18_4_TCPWM0_LINE53)                // B相上桥引脚复用功能

#define MOTOR_B_PORT_L          (GPIO_PRT18)                         // B相下桥控制引脚端口
#define MOTOR_B_PIN_L           (5)                                   // B相下桥控制引脚号
#define MOTOR_B_PIN_HSIOM_L     (P18_5_TCPWM0_LINE_COMPL53)          // B相下桥引脚复用功能

#define MOTOR_C_PORT_H          (GPIO_PRT18)                         // C相上桥控制引脚端口
#define MOTOR_C_PIN_H           (6)                                  // C相上桥控制引脚号
#define MOTOR_C_PIN_HSIOM_H     (P18_6_TCPWM0_LINE51)               // C相上桥引脚复用功能

#define MOTOR_C_PORT_L          (GPIO_PRT18)                         // C相下桥控制引脚端口
#define MOTOR_C_PIN_L           (7)                                  // C相下桥控制引脚号
#define MOTOR_C_PIN_HSIOM_L     (P18_7_TCPWM0_LINE_COMPL51)          // C相下桥引脚复用功能


#define MOTOR_A_TCPWM_TIMER     (TCPWM0_GRP0_CNT48)                  // A相定时器
#define MOTOR_A_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS48)               // A相定时器时钟通道
#define MOTOR_A_TCPWM_ADDR      (0x40381800)                         // A相定时器通道地址(寄存器地址)

#define MOTOR_B_TCPWM_TIMER     (TCPWM0_GRP0_CNT53)                  // B相定时器
#define MOTOR_B_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS53)               // B相定时器时钟通道
#define MOTOR_B_TCPWM_ADDR       (0x40381A80)                         // B相定时器通道地址(寄存器地址)

#define MOTOR_C_TCPWM_TIMER     (TCPWM0_GRP0_CNT51)                  // C相定时器
#define MOTOR_C_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS51)               // C相定时器时钟通道
#define MOTOR_C_TCPWM_ADDR      (0x40381980)                         // C相定时器通道地址(寄存器地址)

#define MOTOR_T_TCPWM_TIMER     (TCPWM0_GRP0_CNT50)                  // 定时器实例
#define MOTOR_T_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS50)               // 定时器时钟通道

/*============================================================================
 * 函数声明
 *============================================================================*/

extern void foc_update(void);

void foc_pwm_adc_init(void);
void foc_pwm_init(uint16_t period);
void foc_adc_init(void);
void trigger_router_init(void);
void foc_pwm_start(void);
void foc_pwm_stop(void);
uint16_t foc_get_adc_a(void);
uint16_t foc_get_adc_b(void);
uint16_t foc_get_adc_c(void);
void pwm_interrupt_init(void);
void foc_pwm_disable(void);
void foc_duty_set(float a_duty, float b_duty, float c_duty);
void safe_pwm_interrupt_start(void);





#endif /* FOC_FOC_PWM_ADC_H */  // 修正头文件保护宏（与开头保持一致）