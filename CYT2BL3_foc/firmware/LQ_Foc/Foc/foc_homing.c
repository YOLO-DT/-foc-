/*
*******************************************************************************
* @file     lq_homing.c
* @brief    多电机归零系统 (根据 THIS_MOTOR_ID 确定)
* @author   chiusir@vip.163.com
* @copyright  版权所有 (C) 2025-2026 北京龙邱科技有限公司
* @website    http://www.lqist.cn
* @taobao     http://longqiu.taobao.com
*
* @description 龙邱科技 CYT2BL3转髋FOC
*
* 开发环境配置:
*   - 使用环境 : IAR Systems 9.40.1
*   - 目标芯片 : CYT2BL3
*   - 外部晶振 : 16.000MHz
*   - 系统PLL  : 160MHz 
*
* @version 5.0 (简化测试版) - 使用统一CAN驱动
* @date    2026.05.21
*******************************************************************************
*/

/*============================================================================
【重要说明：】调试必须用学生电源，或者有过流保护的电源，以防参数不佳烧坏电机或者驱动板；
后期可以通过占空比限幅进行输出控制（位于foc_pwm_adc.h中，limitduty默认是0.8<80%>）；
或者限制电流大小，实现精确控制。
============================================================================*/
/*============================================================================
# 北京龙邱智能科技有限公司——转髋内部测试工程说明
本工程基于 **T2G_Sample_Driver_Library_8.5.0** 基础库文件开发，
完成转髋机构相关驱动与控制功能实现，硬件及功能配置如下：
驱动板型号：LQ-CYT2FOC-V3/V6
## 一、主控单片机
- 型号：CYT2BL3
- 时钟：16MHz 无源晶振
- cm0主频：160MHz;
- cm4主频：160MHz
- 外设总线时钟：80MHz

## 二、电机参数
- 结构：12槽14极
- 极对数：P=7
- 减速比：i=1:7

## 三、PWM 配置
- 模式：中心对齐
- 频率：20kHz
- 引脚分配：           驱动板：
- A相：P14.0 / P14.1-->A：蓝色线
- B相：P18.4 / P18.5-->B：黑色线
- C相：P18.6 / P18.7-->C：红色线
- 控制方式：上下桥独立驱动，带死区保护

## 四、电流采样
- 采样相：U相-P6.5、W相-P6.6
- 采样电阻：5mΩ(V3版默认1毫欧，改为5毫欧)
- 运放：INA240A1 20倍放大
- 采样引脚：P6.6、P6.6
- 重构方式：单电阻重构 V 相电流

## 五、母线电压检测
- 采样引脚：P7.2
- 分压比例：11倍
- ADC 配置：参考电压3.3V，12位采样

## 六、编码器
- 型号：双 AS5047P
- 分辨率：14位角度
- 通信接口：
- 电机端：SPI（P13.0~P13.3）(CYT2BL3背面U9)
- 输出轴：SPI（P6.0~P6.3）(背面U10)   V6单板编码

## 七、通信接口
- 通信方式：CANFD
- 端口：CANFD0-- 8.0 / 8.1 （主控）
- 端口：CANFD1--0.2 /0.3（备用/不用）
- 仲裁段：500KHz
- 数据段：2或者5MHz

## 八、调试串口 使用SCB5         
- 引脚：P7.0、P7.1             
- 波特率：默认 460800 波特率太低，可能有噪声

## 九、按键        
- 引脚：K1--P0.0             
- 引脚：K2--P0.0             

## 十、LED
- 引脚：LED1--P18.1
- 引脚：LED2--P18.3
============================================================================
【按键操作方法:】
K1:正向加速/反向减速，位置加半圈--或者反转
K2:正向减速/反向加速，位置减半圈--或者反转
K1+K2:速度--位置模式切换
============================================================================*/

#include "allheader.h"

/* ==========================================================================
 * 宏定义
 * ========================================================================== */
#define HOMING_SPEED        5.0f      // 归零速度 (rad/s)
#define HOMING_ACCEL        30.0f     // 归零加速度 (rad/s2)
#define HOMING_TOLERANCE    0.05f     // 到位容差 (rad)
#define HOMING_TIMEOUT      10.0f     // 超时时间 (s)

/* ==========================================================================
 * 静态变量：归零状态机 (根据 THIS_MOTOR_ID 选择)
 * ========================================================================== */
static MotorHoming_t s_motor;

extern float target_position;

#pragma diag_suppress=Pa205

/**
 * @brief 获取当前电机配置 (按型号, 编译期确定)
 */
const motor_config_t* get_motor_config(void)   // 根据 motor_id 编译期确定
{
  static const motor_config_t cfg = {
    .motor_id    = THIS_MOTOR_ID,
#if (THIS_MOTOR_ID == LEFT_WALK_MOTOR || THIS_MOTOR_ID == RIGHT_WALK_MOTOR)
    .mode        = FOC_MODE_SPEED_MODE,
    .min_angle   = -500.0f,
    .max_angle   =  500.0f,
#else
    .mode        = FOC_MODE_POSITION_MODE,
    .min_angle   = -14.0f,
    .max_angle   =  14.0f,
#endif
    .name        = "THIS_MOTOR"
  };
  return &cfg;
}

/**
 * @brief 设置电机限位 (根据 THIS_MOTOR_ID 自动匹配)
 */
void foc_init_motor_limits(void)
{
  switch (THIS_MOTOR_ID)
  {
  case LEFT_FRONT_MOTOR:    // 0x51
    foc.angle.min_position =  0.0f;
    foc.angle.max_position = 14.0f;
    break;
    
  case LEFT_BACK_MOTOR:     // 0x52
    foc.angle.min_position = -14.0f;
    foc.angle.max_position =  0.0f;
    break;
        
  case RIGHT_FRONT_MOTOR:   // 0x53
    foc.angle.min_position = -14.0f;
    foc.angle.max_position =  0.0f;
    break;
    
  case RIGHT_BACK_MOTOR:    // 0x54
    foc.angle.min_position =  0.0f;
    foc.angle.max_position = 14.0f;
    break;
    
  case LEFT_WALK_MOTOR:     // 0x55
  case RIGHT_WALK_MOTOR:    // 0x56
    foc.angle.min_position = -500.0f;   // 速度模式, 大范围
    foc.angle.max_position =  500.0f;
    break;
    
  default:
    foc.angle.min_position = -14.0f;
    foc.angle.max_position =  14.0f;
    break;
  }
  
  // 记录当前位置为原点
  foc.angle.origin_angle = foc.angle.cum_angle;
  
  lq_printf("\n [INIT] Motor 0x%02X: origin=%.4f, range=[%.1f, %.1f]",
            THIS_MOTOR_ID,
            foc.angle.origin_angle,
            foc.angle.min_position,
            foc.angle.max_position);
}

/**
 * @brief 初始化系统归零参数 (单电机)
 */
void multi_motor_homing_init(void)
{
  /* 选择减速比参数 */
#if (THIS_MOTOR_ID == LEFT_WALK_MOTOR || THIS_MOTOR_ID == RIGHT_WALK_MOTOR)
  float ratio = 1.0f;       // 行走轮（直驱电机，无减速比）
#else
  float ratio = 7.0f;       // 关节电机减速比
#endif

  s_motor.motor_id          = THIS_MOTOR_ID;
  s_motor.reduction_ratio   = ratio;
  s_motor.balance_position  = 0.0f;
  s_motor.state             = HOMING_STATE_IDLE;
  s_motor.timer             = 0;
  s_motor.current_output_angle = 0.0f;
  s_motor.target_motor_angle  = 0.0f;

  lq_printf("\n [HOMING] Init: ID=0x%02X Ratio=%.1f", THIS_MOTOR_ID, ratio);
}

/**
 * @brief 启动归零运动 (单电机)
 */
void multi_motor_homing_start(void)
{
  s_motor.state = HOMING_STATE_MOVING;
  s_motor.timer = 0;

  float current_angle = foc.angle.mech_angle;
  float target_pos      = s_motor.balance_position;
  float pos_error       = target_pos - current_angle;
  float abs_error       = (pos_error > 0.0f) ? pos_error : -pos_error;

  lq_printf("\n [HOMING] Motor 0x%02X Start:", THIS_MOTOR_ID);
  lq_printf("  Current: %.4f rad", current_angle);
  lq_printf("  Target:  %.4f rad", target_pos);

  /* 最短路径处理: 选择较短路径 */
  if (abs_error > 3.14159f)
  {
    if (pos_error > 0.0f)
      pos_error -= 6.28318f;
    else
      pos_error += 6.28318f;
      
    abs_error = (pos_error > 0.0f) ? pos_error : -pos_error;
    lq_printf("  Shortest path: error=%.4f rad", pos_error);
  }

  /* 位置限幅 */
  float motor_limit = 7.35f;
  float final_target = current_angle + pos_error;

  if (final_target > motor_limit) final_target =  motor_limit;
  if (final_target < -motor_limit) final_target = -motor_limit;

  /* 设置目标 */
  s_motor.target_motor_angle = final_target;
  target_position            = final_target;
  foc.control.target_angle   = final_target;

  lq_printf("  Final:   %.4f rad", final_target);
}

/**
 * @brief 归零任务 (500Hz周期调用)
 */
void multi_motor_homing_task(void)
{
  if (s_motor.state != HOMING_STATE_MOVING)
    return;

  s_motor.timer++;

  float current = foc.angle.mech_angle;
  float error   = s_motor.target_motor_angle - current;
  float abs_err = (error > 0.0f) ? error : -error;

  if (abs_err < HOMING_TOLERANCE)
  {
    s_motor.state = HOMING_STATE_ARRIVED;
    lq_printf("\n [HOMING] Motor 0x%02X Arrived!", THIS_MOTOR_ID);
  }

  if (s_motor.timer > HOMING_TIMEOUT * 1000)
  {
    s_motor.state = HOMING_STATE_ERROR;
    lq_printf("\n [HOMING] Motor 0x%02X Timeout!", THIS_MOTOR_ID);
  }
}

/**
 * @brief 设置平衡位置 (用于原点/零点)
 */
void homing_set_motor_position(float position)
{
  s_motor.balance_position = position;
  lq_printf("\n [HOMING] Set balance pos: %.4f rad", position);
}

/**
 * @brief 获取归零状态
 */
HomingState_t homing_get_motor_state(void)
{
  return s_motor.state;
}

/**
 * @brief 检查是否全部完成
 */
uint8_t homing_is_all_done(void)
{
  return (s_motor.state == HOMING_STATE_ARRIVED ||
          s_motor.state == HOMING_STATE_IDLE);
}

/**
 * @brief 获取归零配置指针
 */
MotorHoming_t* get_motor_homing_config(void)
{
  return &s_motor;
}