/*******************************************************************************
 * @file                LQ_motor.h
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

#ifndef _LQ_MOTOR_H_
#define _LQ_MOTOR_H_

#include "LQ_PWM.h"
#include "LQ_key.h"
#include "LQ_LED.h"
#include "LQ_UART.h"

/**
  USE_MT7971_7843_SW2
  USE_DRV8701_SW2
  USE_DRV8701_SW3
  USE_DRV8701_SW4
**/
#define  USE_DRV8701_SW3    // 选择使用的驱动板

#define Motor_MAX_DUTY            (10000)       // 最大占空比值，即PWM初始化返回值
/**
 * 无刷电机控制信号PWM 有效范围50-300Hz @高电平 1-2ms对应油门0-100%
 * eg:BL_freq_Hz = 100，分辨率1/1000 占空比范围 1000-2000对应1-2ms
 * eg:BL_freq_Hz = 300，分辨率1/3000 占空比范围 3000-6000对应1-2ms
 */ 
#define BL_freq_Hz                (100)         // 无刷PWM频率，推荐100Hz-300Hz注意修改批评率占空比范围也会变化，需要重新调整
#define Servco_freq_Hz            (300)         // 舵机PWM频率，推荐50Hz -300Hz注意修改批评率占空比范围也会变化，需要重新调整


#define Servo_Delta               (100 )        // 舵机左右转动的差值，与舵机型号，拉杆和舵机臂长有关，防止卡死
#define Servo_Left_Max            (Servo_Center_Mid+Servo_Delta)      // 舵机左转极限值, 建议安装前先让舵机到中值
#define Servo_Right_Min           (Servo_Center_Mid-Servo_Delta)      // 舵机右转极限值，此值跟舵机放置方式有关，立式


#if (300 == Servco_freq_Hz)                     // if 设置舵机频率为300Hz
#define Servo_duty_Min            (1500)
#define Servo_duty_Max            (7500)      
#define Servo_Center_Mid          (4500)        // 舵机直行中值
#elif (100 == Servco_freq_Hz)                   // if 设置舵机频率为100Hz
#define Servo_Duty_MIN            (500 )  
#define Servo_Duty_MAX            (1500) 
#define Servo_Median              (2500)
#elif (50 == Servco_freq_Hz)                    // if 设置舵机频率为50Hz
#define Servo_Duty_MIN            (250 )  
#define Servo_Duty_MAX            (1250) 
#define Servo_Median              (750 )
#endif

#if (300 == BL_freq_Hz)
#define Bl_Min_duty               (3000)        // 无刷电机最小占空比值
#define Bl_Max_duty               (6000)        // 无刷电机最大占空比值
#elif(100 == BL_freq_Hz)
#define Bl_Min_duty               (1000)        // 无刷电机最小占空比值
#define Bl_Max_duty               (2000)        // 无刷电机最大占空比值
#elif(50 == BL_freq_Hz)
#define Bl_Min_duty               (500 )        // 无刷电机最小占空比值
#define Bl_Max_duty               (1000)        // 无刷电机最大占空比值
#endif


void LQ_motor_init(uint16_t freq_Hz);
void MotorCtrl_SW2(int16_t motor1,int16_t motor2);
void MotorCtrl_SW3(int16_t motor1,int16_t motor2,int16_t motor3);
void MotorCtrl_SW4(int16_t motor1,int16_t motor2,int16_t motor3,int16_t motor4);

void LQ_Servo_init(uint16_t freq_Hz);      // 用户根据实际初始化，自定义参考此函数内容
void LQ_Blmotor_init(uint16_t freq_Hz);    // 用户根据实际初始化，自定义参考此函数内容

void Servo_Ctrl(GPIO_TCP_t PWM_Pin, uint16_t duty);   // 设置占空比值，带限幅，自定义参考此函数内容
void Blmotor_Ctrl(GPIO_TCP_t PWM_Pin, uint16_t duty); // 设置占空比值，带限幅，自定义参考此函数内容

void Test_motor(void);
void Test_servo(void);
void Test_BLmotor(void);


#endif



