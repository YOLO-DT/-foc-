/*
******************************************************************************
***
* @file    foc_pwm_adc.c
* @brief   FOC PWM与ADC采样驱动
* @version 3.4
* @date    2026.03.27
* @IDE     IAR9.40.1
* @author  chiusir
******************************************************************************
*/

#ifndef FOC_FOC_PWM_ADC_H  // 防止头文件重复包含
#define FOC_FOC_PWM_ADC_H

#include "allheader.h"

// 全局变量声明
extern volatile int g_need_print;
extern uint32_t g_pwm_cnt_debug;
extern uint32_t g_pwm_period_debug;
extern uint16_t g_adc_u_debug;
extern uint16_t g_adc_w_debug;

extern volatile uint16_t g_adc_a_result;    // ADC A相电流采样结果/母线电压采样
extern volatile uint16_t g_adc_b_result;    // ADC B相电流采样结果/母线电压采样
extern volatile uint16_t g_adc_c_result;    // ADC C相电流采样结果/母线电压采样
extern volatile uint32_t g_system_tick_1ms; // 系统毫秒时间
/*============================================================================
* 宏定义
*============================================================================*/
//Sample time (aperture) in ADC clock cycles.  Minimum is 1 (0 gives the same result as 1), minimum time
//needed for proper settling is at least 412ns, i.e.11clock cycles at the max frequency of 26.7MHz.
#define FOC_ADC_SAMPLE_TIME     9      // ADC采样时间，以ADC时钟周期为单位，取9个时钟周期，9*50ns=450ns>412ns


#define limitduty             0.8f     // PWM占空比限幅，防止过流，可调范围0.3~1


/**
 * @brief PWM周期计数值
 * @note  时钟频率(80MHz) / PWM频率(20kHz) =4000
 *        因此周期值为4000，对应20kHz，计数范围0~4000
 */
#define PWM_TIMER_PERIOD               4000UL

// 为避开开关噪声，PWM中点偏移量，提前触发ADC采样，约3.5us
// 实际采样窗口：传播延时(2-3us) + 采样时间(1.875us) = 约3.875-4.875us
// 因此 INA240 需要建立时间t=2-3us
// 在PWM中点前偏移约95个计数，对应约20+微秒？实际用于避开开关噪声
#define PWM_TIMER_PERIOD_HALF_OFFSET          (uint16_t)(95)

/**
 * @brief PWM中点计数值
 * @note  PWM周期1/2处触发ADC采样，计数值约为2000
 */
#define PWM_TIMER_PERIOD_HALF          (uint16_t)(PWM_TIMER_PERIOD/2-PWM_TIMER_PERIOD_HALF_OFFSET)


/**
 * @brief PWM死区时间（TCPWM死区计数值）
 * @note  死区计数值为20，对应时间20 / 160MHz = 125ns
 *        用于上下桥互补PWM，防止直通
 */
#define PWM_DEAD_TIME                  (uint16_t)(20)

/**
 * @brief FOC控制中断通道
 * @note  使用A相PWM定时器中断，作为FOC控制周期中断
 */
#define MOTOR_TCPWM_ISR_CHANNEL        (tcpwm_0_interrupts_50_IRQn)

/* ============================ TCPWM触发输出寄存器 ============================ */
/**
 * @brief TR_OUT_SEL触发输出选择寄存器偏移
 * @note  TCPWM触发输出选择寄存器偏移 + 0x0054
 */
#define TCPWM_TR_OUT_SEL_OFFSET        0x0054

/**
 * @brief TR_OUT_EN触发输出使能寄存器偏移
 * @note  TCPWM触发输出使能寄存器偏移 + 0x0050，写1使能触发输出
 */
#define TCPWM_TR_OUT_EN_OFFSET         0x0050

/* ============================ 电机GPIO引脚定义 ============================ */
#define MOTOR_A_PORT_H          (GPIO_PRT14)                         // A相上桥端口
#define MOTOR_A_PIN_H           (0)                                    // A相上桥引脚号
#define MOTOR_A_PIN_HSIOM_H     (P14_0_TCPWM0_LINE48)                // A相上桥复用功能

#define MOTOR_A_PORT_L          (GPIO_PRT14)                         // A相下桥端口
#define MOTOR_A_PIN_L           (1)                                    // A相下桥引脚号
#define MOTOR_A_PIN_HSIOM_L     (P14_1_TCPWM0_LINE_COMPL48)          // A相下桥复用功能
 

#define MOTOR_B_PORT_H          (GPIO_PRT18)                         // B相上桥端口
#define MOTOR_B_PIN_H           (4)                                   // B相上桥引脚号
#define MOTOR_B_PIN_HSIOM_H     (P18_4_TCPWM0_LINE53)                // B相上桥复用功能

#define MOTOR_B_PORT_L          (GPIO_PRT18)                         // B相下桥端口
#define MOTOR_B_PIN_L           (5)                                   // B相下桥引脚号
#define MOTOR_B_PIN_HSIOM_L     (P18_5_TCPWM0_LINE_COMPL53)          // B相下桥复用功能

#define MOTOR_C_PORT_H          (GPIO_PRT18)                         // C相上桥端口
#define MOTOR_C_PIN_H           (6)                                  // C相上桥引脚号
#define MOTOR_C_PIN_HSIOM_H     (P18_6_TCPWM0_LINE51)               // C相上桥复用功能

#define MOTOR_C_PORT_L          (GPIO_PRT18)                         // C相下桥端口
#define MOTOR_C_PIN_L           (7)                                  // C相下桥引脚号
#define MOTOR_C_PIN_HSIOM_L     (P18_7_TCPWM0_LINE_COMPL51)          // C相下桥复用功能


#define MOTOR_A_TCPWM_TIMER     (TCPWM0_GRP0_CNT48)                  // A相PWM定时器
#define MOTOR_A_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS48)               // A相PWM时钟
#define MOTOR_A_TCPWM_ADDR      (0x40381800)                         // A相PWM定时器基地址(调试用基地址)

#define MOTOR_B_TCPWM_TIMER     (TCPWM0_GRP0_CNT53)                  // B相PWM定时器
#define MOTOR_B_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS53)               // B相PWM时钟
#define MOTOR_B_TCPWM_ADDR       (0x40381A80)                         // B相PWM定时器基地址(调试用基地址)

#define MOTOR_C_TCPWM_TIMER     (TCPWM0_GRP0_CNT51)                  // C相PWM定时器
#define MOTOR_C_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS51)               // C相PWM时钟
#define MOTOR_C_TCPWM_ADDR      (0x40381980)                         // C相PWM定时器基地址(调试用基地址)

#define MOTOR_T_TCPWM_TIMER     (TCPWM0_GRP0_CNT50)                  // 触发PWM定时器
#define MOTOR_T_TCPWM_CLOCK     (PCLK_TCPWM0_CLOCKS50)               // 触发PWM时钟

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





#endif /* FOC_FOC_PWM_ADC_H */  // 头文件结束，防止重复包含