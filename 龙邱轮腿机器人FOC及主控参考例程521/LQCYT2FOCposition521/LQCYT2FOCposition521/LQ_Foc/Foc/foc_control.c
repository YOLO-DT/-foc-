/*
*******************************************************************************
* @file       foc_control.c
* @brief      FOC控制 - 完整适配新结构体 + 增强锁定 + 位置环PID结构体
* @author     chiusir@vip.163.com
* @copyright  版权所有 (C) 2025-2026 北京龙邱科技有限公司
* @website    http://www.lqist.cn
* @taobao     http://longqiu.taobao.com
*
* @description 龙邱科技 CYT2BL3轮腿FOC
*
* 开发环境配置:
*   - 使用环境 : IAR Systems 9.40.1
*   - 目标芯片 : CYT2BL3
*   - 外置晶振 : 16.000MHz
*   - 系统PLL  : 160MHz 
*
* @version 5.0 (简化测试版) - 使用统一CAN驱动
* @date    2026.05.21
*******************************************************************************
*/

/*============================================================================
【重要说明：】调试必须用学生电源，或者有过流保护的电源，以防参数不佳烧坏电机或者驱动板，
后期可以通过占空比限幅进行输出控制（位于foc_pwm_adc.h中，limitduty默认是0.8<80%>）
或者限制电流大小，实现精确控制。
============================================================================*/
/*============================================================================
# 北京龙邱智能科技有限公司——轮腿内部测试工程说明
本工程基于 **T2G_Sample_Driver_Library_8.5.0** 基础库文件开发，
完成轮腿机构相关驱动与控制功能实现，硬件及功能配置如下：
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
- C相：P18.6 / P18.7-->C：红色线线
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
- 输出轴：SPI（P6.0~P6.3）(背面U10)   V6单磁编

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
K1:正向加速/反向减速，位置加半圈--或者反之
K2:正向减速/反向加速，位置减版权--或者反之
K1+K2:速度--位置模式切换
============================================================================*/

#include "allheader.h"

#pragma diag_suppress=Pa205
/*============================================================================*/
/*                              全局变量                                       */
/*============================================================================*/
foc_t foc;                              // FOC主控制结构体（存储所有FOC运行时参数）
foc_ee_data_t ee_data;           // EEPROM持久化数据（存储校准参数、ADC偏移等）

// 保存校准数据到Flash  
foc_calib_data_t calib_data;
extern uint8_t calibration_result;  // 校准结果 0-成功 1-失败

// 按键控制全局变量（新增）
uint8_t control_mode = FOC_MODE_SPEED_MODE;   // 默认控制模式：速度模式
float target_position = 0.0f;           // 位置模式目标值（单位：弧度）
float pos_step_rounds = 1.0f;           // 位置步长（1.0圈 = 2π rad）

// 故障信息缓存（用于foc_print_status输出）
extern char fault_info[64];       // 故障详细信息字符串缓冲区

uint8_t calibration_done = 0; 

static uint32_t protect_check_cnt = 0;  // 保护检查计数器（降低保护检查频率）

// ★ 调试用：中断计数器（用于确认中断是否触发）
volatile uint32_t foc_update_count = 0;

// 函数前置声明
void speed_loop(void);
void position_loop(void);
extern uint8_t motor_position_save(motor_position_data_t* data);
extern uint8_t motor_position_load(motor_position_data_t* data);
/*============================================================================*/
/*                key_scan函数(手动调整位置参数)                               */
/* 功能：扫描按键状态，实现位置模式启停和位置调节                             */
/* 按键逻辑：                                                                 */
/*   - KEY1单击：位置 +1圈（2π rad）                                         */
/*   - KEY2单击：位置 -1圈（-2π rad）                                        */
/*   - 双键同时按下：紧急停止 → STOP模式                                      */
/* 防抖处理：通过状态机避免按键抖动导致的误触发                               */
/*============================================================================*/
void key_scan(void)
{
  static uint8_t key1_pressed = 0;
  static uint8_t key2_pressed = 0;
  static uint8_t both_pressed = 0;
  
  uint8_t key1_state = (Cy_GPIO_Read(KEY1_PORT, KEY1_PIN) == KEY_PRESSED) ? 1 : 0;
  uint8_t key2_state = (Cy_GPIO_Read(KEY2_PORT, KEY2_PIN) == KEY_PRESSED) ? 1 : 0;
  
  // ==================== 停止模式下按键启动 ====================
  if (foc.control.run_mode == FOC_MODE_STOP)
  {
    // KEY1 或 KEY2: 启动位置模式
    if (key1_state && !key2_state && !key1_pressed)
    {
      key1_pressed = 1;
    }
    else if (!key1_state && key1_pressed && !key2_state)
    {
      key1_pressed = 0;
      foc.control.run_mode = FOC_MODE_POSITION_MODE;
      control_mode = FOC_MODE_POSITION_MODE;
      foc.control.target_angle = foc.angle.cum_angle;  // 锁定当前位置
    }
    
    if (key2_state && !key1_state && !key2_pressed)
    {
      key2_pressed = 1;
    }
    else if (!key2_state && key2_pressed && !key1_state)
    {
      key2_pressed = 0;
      foc.control.run_mode = FOC_MODE_POSITION_MODE;
      control_mode = FOC_MODE_POSITION_MODE;
      foc.control.target_angle = foc.angle.cum_angle;  // 锁定当前位置
    }
    return;
  }
  
  // ==================== 位置模式下的按键处理 ====================
  
  // 双键紧急停止
  if (key1_state && key2_state)
  {
    if (!both_pressed)
    {
      both_pressed = 1;
      // 清零PID积分
      foc.control.target_speed = 0.0f;
      foc.angle.ramped_target_speed = 0.0f;
      foc.pid_speed.integral = 0.0f;
      foc.pid_pos.integral = 0.0f;
      foc.pid_current.iq_integral = 0.0f;
      foc.pid_current.id_integral = 0.0f;
      // 切换到停止模式
      foc.control.run_mode = FOC_MODE_STOP;
      control_mode = FOC_MODE_STOP;
    }
  }
  else
  {
    both_pressed = 0;
    
    // KEY1: 位置 +2圈
    if (key1_state && !key1_pressed)
    {
      key1_pressed = 1;
    }
    else if (!key1_state && key1_pressed)
    {
      key1_pressed = 0;
      foc_set_target_position_inc(PI2, 220);
    }
    
    // KEY2: 位置 -2圈
    if (key2_state && !key2_pressed)
    {
      key2_pressed = 1;
    }
    else if (!key2_state && key2_pressed)
    {
      key2_pressed = 0;
      foc_set_target_position_inc(-PI2, 100);
    }
  }
}

/*============================================================================*/
/*                                FOC主控制函数                               */
/* 功能：FOC主循环控制，在中断中调用（20kHz）                                 */
/* 执行顺序：                                                                 */
/*  1. 系统时序更新                                                           */
/*  2. 编码器读取 → 电角度转换                                                */
/*  3. 停止模式处理                                                           */
/*  4. 位置环（500Hz）→ 速度环（1000Hz）→ 电流环 → SVPWM调制                 */
/*============================================================================*/
void foc_update(void)
{
  // ==================== 系统更新 ====================
  foc_sys_tick_update();
  as5047p_update(&foc.angle.raw_angle, &foc.angle.cum_angle);
  el_angle_conversion();
  
  // ==================== 按键扫描 ====================
  if ((foc.timing.timestamp % foc.timing.angle_loop_cnt) == 0)
  {
    key_scan();
  }
  
  // ==================== 停止模式检查 ====================
  if (foc.control.run_mode == FOC_MODE_STOP)
  {
    // 动态ADC零点跟踪（热漂移补偿）
    if (!foc.control.fault_flag)
    {
      foc.current.adc_offset[0] += ((float)g_adc_a_result - foc.current.adc_offset[0]) * 0.01f;
      foc.current.adc_offset[1] += ((float)g_adc_b_result - foc.current.adc_offset[1]) * 0.01f;
      foc.current.adc_offset[0] = LIMIT(foc.current.adc_offset[0], 2000.0f, 2096.0f);
      foc.current.adc_offset[1] = LIMIT(foc.current.adc_offset[1], 2000.0f, 2096.0f);
    }
    
    foc_duty_set(0.0f, 0.0f, 0.0f);
    foc.current.iq_ref = 0.0f;
    foc.current.id_ref = 0.0f;
    return;
  }
  
  // ==================== 电流采样 ====================
  current_sample();
  
  // ==================== 保护检查 ====================
  protect_check_cnt++;
  if (protect_check_cnt >= PROTECT_CHECK_CNT)
  {
    protect_check_cnt = 0;
    protect_check();
    if (foc.control.fault_flag)
    {
      foc_duty_set(0.0f, 0.0f, 0.0f);
      foc.current.iq_ref = 0.0f;
      foc.current.id_ref = 0.0f;
      return;
    }
  }
  
  // ==================== 位置环 ====================
  if ((foc.timing.timestamp % foc.timing.angle_loop_cnt) == 0)
  {
    if (calibration_result == 0)
    {
      position_loop();
    }
  }
  
  // ==================== 速度环（位置模式内环）====================
  if ((foc.timing.timestamp % foc.timing.speed_loop_cnt) == 0)
  {
    speed_update();
    
    if (calibration_result == 0)
    {
      speed_loop();
    }
  }
  
  // ==================== 电流环 ====================
  clarke_transform();
  park_transform();
  current_amplitude_calc();
  current_loop();
  svpwm_calc();
}

/*============================================================================*/
/*                                 FOC初始化                                  */
/* 功能：FOC系统初始化，配置所有默认参数和外设                               */
/* 执行时机：系统上电后仅执行一次                                             */
/*============================================================================*/
/**
* @brief FOC (磁场定向控制) 系统初始化函数
* @note  完成内存清零、参数配置、外设初始化、校准加载、中断启动等全套初始化流程
*/
void foc_init(void)
{
  // ===================== 内存清零 =====================
  // 清空FOC核心控制结构体，避免随机值干扰
  memset(&foc, 0, sizeof(foc_t));
  // 清空电机关联参数存储结构体
  memset(&ee_data, 0, sizeof(foc_ee_data_t));
  // 清空故障信息记录数组
  memset(fault_info, 0, sizeof(fault_info));
  // 校准结果标志：1=未校准/校准失败，0=校准成功
  calibration_result = 1;
  
  // ===================== 基础时序配置 =====================
  // FOC主控制频率
  foc.timing.freq = FOC_MAIN_FREQ;
  // 主控制周期 = 1/主频率
  foc.timing.ts = 1.0f / FOC_MAIN_FREQ;
  // 速度环控制频率
  foc.timing.speed_loop_freq = FOC_SPEED_LOOP_FREQ;
  // 位置环控制频率
  foc.timing.angle_loop_freq = FOC_ANGLE_LOOP_FREQ;
  // 速度环控制周期
  foc.timing.speed_loop_ts = 1.0f / FOC_SPEED_LOOP_FREQ;
  // 位置环控制周期
  foc.timing.angle_loop_ts = 1.0f / FOC_ANGLE_LOOP_FREQ;
  // 速度环执行计数分频（主循环次数）
  foc.timing.speed_loop_cnt = (uint32_t)(FOC_MAIN_FREQ / FOC_SPEED_LOOP_FREQ);
  // 位置环执行计数分频（主循环次数）
  foc.timing.angle_loop_cnt = (uint32_t)(FOC_MAIN_FREQ / FOC_ANGLE_LOOP_FREQ);
  // 通信超时阈值（单位：秒）
  foc.timing.comm_timeout_th = 5.0f;
  // 通信超时功能禁用
  foc.timing.comm_timeout_enable_flag = false;
  
  // ===================== 电机本体参数 =====================
  // 电机极对数
  foc.motor.pole_pairs = 7;
  // 编码器方向不反向
  foc.motor.encoder_dir_reverse = false;
  // 编码器丢失标志初始化为未丢失
  foc.motor.encoder_lose_flag = false;
  // 电机校准电流（实际3A，适配5毫欧采样电阻）
  foc.motor.calibration_current = 2.5f;
  // 编码器角度偏移初始值
  foc.motor.encoder_angle_offset = 0.0f;
  foc.angle.origin_angle= 0.0f;
  // ===================== 关节传动参数 =====================
  // 电机ID号
  foc.joint.motor_id = 0;
  // 关节减速比
  foc.joint.reduction_ratio = 1.0f;
  // 关节输出方向不反向
  foc.joint.joint_output_reversal = false;
  
  // ===================== 三环PID参数配置 =====================
  // 电流环PID（最内环，响应最快）- 适配5毫欧采样电阻
  foc.pid_current.kp = 0.22f;      // 加快电流响应
  foc.pid_current.ki = 7.0f;       // 适当提高增益
  foc.pid_current.kd = 0.0f;
  foc.pid_current.ki_limit = 7.0f;  // 适当提高积分限幅
  foc.pid_current.out_limit = 9.0f;        // 回退（SVPWM已放开调制）  // 提高电压输出限幅(配合95%调制)
  
  // ★ 速度环PID（配合位置环加强）- 适配5毫欧采样电阻
  foc.pid_speed.kd = 0.0f;  
  foc.pid_speed.kp = 0.28f;        // 提高低速扭矩响应
  foc.pid_speed.ki = 0.45f;        // 兼顾低速扭矩与防过冲
  foc.pid_speed.ki_limit = 4.0f;                // 回退
  foc.pid_speed.out_limit = 30.0f;          // 匹配30A电流限幅
  
  // ★ 弹跳模式参数,位置环：提高增益，增加定位精度
  foc.pid_pos.kp = 18.0f;          // 适度提高（原15）          // 提高位置环增益
  foc.pid_pos.ki = 0.30f;           // 适度提高（原0.3）           // 提高积分
  foc.pid_pos.kd = 0.3f;           // 回退保留阻尼           // 降低阻尼，加快响应
  foc.pid_pos.ki_limit = 10.0f;              // 回退
  foc.pid_pos.out_limit = 280.0f;  // 回调（原250）  // 提高输出限幅，支持更高转速
  
  // ===================== 运动控制参数 =====================
  foc.control.speed_step = 50.0f;        // 速度加减速步长（大幅提高加速能力，支持瞬间爆发力）
  foc.control.speed_limit = 300.0f;      // 最大转速300rad/s
  foc.control.angle_limit = POSITION_LIMIT; // 角度位置限制
  foc.control.current_limit = 25.0f;     // 最大电流30A（兼顾扭矩与硬件安全）
  
  // ===================== 硬件滤波参数 =====================
  foc.current.current_filter_k = 0.95f;  // 电流采样滤波系数
  foc.angle.speed_filter_k = 0.3f;       // 转速计算滤波系数
  foc.voltage.vbus_filter_k = 0.995f;    // 母线电压滤波系数
  
  // ===================== 加减速最大限制 =====================  
  foc.angle.plus_accel_max = 500.0f;
  foc.angle.minus_accel_max = 500.0f;
  
  // ===================== 硬件保护阈值 =====================
  foc.protect.over_current_th = OVER_CURRENT_TH;     // 过流保护阈值
  foc.protect.over_voltage_th = OVER_VOLTAGE_TH;     // 过压保护阈值
  foc.protect.under_voltage_th = UNDER_VOLTAGE_TH;   // 欠压保护阈值
  foc.protect.over_temp_th = OVER_TEMP_TH;           // 过温保护阈值
  foc.protect.voltage_limit = OVER_VOLTAGE_TH;       // 电压软件限制值
  
  // ===================== ADC采样零点默认值 =====================
  foc.current.adc_offset[0] = ADC_OFFSET_DEFAULT;    // 相电流ADC0偏移
  foc.current.adc_offset[1] = ADC_OFFSET_DEFAULT;    // 相电流ADC1偏移
  
  // ===================== 底层外设初始化 =====================
  foc_sys_tick_init();          // 系统时钟Tick初始化
  AS5047P_SCB3_Init();          // AS5047P磁编码器初始化
  
  // 读取编码器原始数据，打印调试信息
  lq_printf("\n [ENC] AS5047=%05d ", as5047p_scb3_read_data(0xFFFF) & 0x3fff);
  
  init_sin_table();              // 正弦函数查表初始化（FOC坐标变换用）
  foc_adc_init();                // 电机相电流ADC初始化
  // PWM初始化：配置载波频率/周期
  foc_pwm_init((uint32_t)(SOURCE_CLOCK_FRQ / FOC_MAIN_FREQ));
  foc_pwm_start();               // 开启PWM输出
  
  // ===================== ADC零点自动校准 =====================
  foc_measure_adc_offset();
  
  // ===================== 初始控制模式配置 =====================
  control_mode = FOC_MODE_POSITION_MODE;         // 全局控制模式：位置模式
  foc.control.run_mode = FOC_MODE_POSITION_MODE; // FOC运行模式：位置模式
  foc.control.target_speed = 0.0f;               // 初始目标速度=0
  target_position = 0.0f;                       // 初始目标位置=0
  
  // 多电机启动时间错开，避免同时上电电流冲击
  if (THIS_MOTOR_ID < 100)
    delayms((100 - THIS_MOTOR_ID) * 10);
  
  foc.voltage.vbus = 12.5f;         // 默认母线电压初始值
  protect_check_cnt = 0;            // 保护检测计数器清零
  
  // ===================== Flash存储的校准数据加载 =====================
  lq_printf("\n [FOC_CALIB] Starting Flash init...");
  foc_calib_init();  // 初始化Flash，必须先调用
  lq_printf("\n [FOC_CALIB] Flash init done");
  
  // ===================== 从Flash读取校准数据 =====================
  lq_printf("\n [FOC_CALIB] Loading from Flash...");
  uint8_t calib_loaded = foc_calib_load(&calib_data);
  
  if(calib_loaded == 1)
  {
    // 开机实测ADC零点 vs Flash保存值
    float adc0_delta = fabsf(foc.current.adc_offset[0] - calib_data.adc_offset[0]);
    float adc1_delta = fabsf(foc.current.adc_offset[1] - calib_data.adc_offset[1]);
    uint8_t adc_match = (adc0_delta < 5.0f) && (adc1_delta < 5.0f);
    uint8_t no_key    = (Cy_GPIO_Read(KEY1_PORT, KEY1_PIN) == KEY_RELEASED)
                     && (Cy_GPIO_Read(KEY2_PORT, KEY2_PIN) == KEY_RELEASED);
    
    if(adc_match && no_key)
    {
      foc.motor.el_angle_offset = calib_data.el_angle_offset;  // 硬件特性，用旧值
      // adc_offset[0/1] ← 保持开机实测值，不覆盖！
      calibration_result = 0;
    }
    else
    {
      calibration_result = 1;
      foc_calibration_task_fixed();  // 重新校准
    }
  }
  else
  {
    calibration_result = 1;
    foc_calibration_task_fixed();  // 无数据→校准
  }
  
  // ===================== 延时等待系统稳定 =====================
  delayms(50);
  
  // ===================== 首次读取编码器 =====================
  as5047p_update(&foc.angle.raw_angle, &foc.angle.cum_angle);
  
  // ===================== 清零所有PID和目标值（中断开启前） =====================
  foc.pid_pos.integral = 0.0f;
  foc.pid_pos.last_err = 0.0f;
  foc.pid_speed.integral = 0.0f;
  foc.pid_speed.last_err = 0.0f;
  foc.pid_current.id_integral = 0.0f;
  foc.pid_current.iq_integral = 0.0f;
  foc.control.target_speed = 0.0f;
  foc.angle.ramped_target_speed = 0.0f;
  foc.current.iq_ref = 0.0f;
  foc.current.id_ref = 0.0f;
  
    // ===================== 初始化限位和回零系统 =====================
  foc_init_motor_limits();
  multi_motor_homing_init();  
  
  // foc_init() 末尾
  pwm_interrupt_init();
  
  // ★ 短暂stop等待系统稳定
  foc.control.run_mode = FOC_MODE_STOP;
  delayms(100);  // 100ms稳定时间
  
  // ★ 自动启动位置模式
  as5047p_update(&foc.angle.raw_angle, &foc.angle.cum_angle);
  foc.control.target_angle = foc.angle.cum_angle;
  target_position = foc.angle.cum_angle;   
  

  // ===================== 根据电机ID设置运行模式 =====================
  foc.control.run_mode = FOC_MODE_POSITION_MODE;
  control_mode = FOC_MODE_POSITION_MODE;
  lq_printf("\n [MODE] POSITION_MODE (Joint Motor)");  
  
  foc.control.manual_control = 1;
  
  lq_printf("\n [INIT] FOC complete! pos=%.2f", foc.angle.cum_angle);
  
  // ===================== CANFD通信初始化 =====================
  LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
  LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD0_RxMsgCallback);
}



/*============================================================================*/
/*                              速度测量                                       */
/* 功能：基于编码器角度增量计算机械速度，带滤波和零速判断                     */
/* 执行频率：速度环频率（1000Hz）                                             */
/* 计算逻辑：                                                                 */
/*  1. 角度增量 = 当前累计角度 - 上一次角度                                   */
/*  2. 原始速度 = 角度增量 × 速度环频率                                       */
/*  3. 一阶低通滤波（0.3新值+0.7旧值）                                       */
/*  4. 零速判断：连续3次低于阈值则置零                                        */
/* 优化点：滤波+零速判断，避免速度抖动                                       */
/*============================================================================*/
void speed_update(void)
{
  static float last_cum_angle = 0;
  static float last_speed = 0;
  static uint32_t zero_speed_cnt = 0;
  
  if (foc.motor.encoder_lose_flag || foc.control.run_mode == FOC_MODE_STOP)
  {
    foc.angle.mech_speed = 0.0f;
    foc.angle.elec_speed = 0.0f;
    foc.joint.joint_speed = 0.0f;
    foc.control.moving_flag = false;
    return;
  }
  
  // 角度增量防跳变
  float angle_delta = foc.angle.cum_angle - last_cum_angle;
  angle_delta = LIMIT(angle_delta, -PI/2, PI/2);
  
  // 原始速度计算
  float raw_speed = angle_delta * foc.timing.speed_loop_freq;
  
  // 分速域滤波
  float filter_k = foc.angle.speed_filter_k;
  if (ABS(raw_speed) < LOW_SPEED_THRESHOLD)
    filter_k = 0.04f; // 低速增强滤波
  
  foc.angle.mech_speed = raw_speed * filter_k + last_speed * (1 - filter_k);
  last_speed = foc.angle.mech_speed;
  last_cum_angle = foc.angle.cum_angle;
  
  // 零速判断
  if (ABS(foc.angle.mech_speed) < ZERO_SPEED_THRESHOLD)
  {
    zero_speed_cnt++;
    if (zero_speed_cnt > 3)
    {
      foc.angle.mech_speed = 0.0f;
      foc.angle.elec_speed = 0.0f;
      foc.joint.joint_speed = 0.0f;
      foc.control.moving_flag = false;
      zero_speed_cnt = 0;
    }
  }
  else
  {
    zero_speed_cnt = 0;
    foc.control.moving_flag = true;
  }
  
  // 方向标志更新
  foc.control.direction_flag = (foc.angle.mech_speed >= 0);
}

/*============================================================================*/
/*                              速度环控制（简化稳定版）                         */
/* 功能：速度闭环控制，输出IQ参考值到电流环                                   */
/* 执行频率：1000Hz                                                           */
/* 关键优化（稳定优先）：                                                      */
/* 1. 位置模式且目标速度为0时，跳过速度环（位置环直接控制力矩）               */
/* 2. 低速时降低PID增益，避免低频抖动                                         */
/* 3. 零速处理：死区内清零输出，低速反向小电流制动                           */
/* 4. 微分滤波：一阶低通滤波微分项，抑制高频噪声                             */
/* 5. 电流限幅：低速限幅1.5A，高速限幅输出上限                               */
/*============================================================================*/
void speed_loop(void)
{
  if (foc.control.run_mode != FOC_MODE_SPEED_MODE && foc.control.run_mode != FOC_MODE_POSITION_MODE)
    return;
  
  if (foc.motor.encoder_lose_flag || foc.control.run_mode == FOC_MODE_STOP)
  {
    foc.current.iq_ref = 0.0f;
    foc.pid_speed.integral = 0.0f;
    return;
  }
  
  float speed_error = foc.control.target_speed - foc.angle.mech_speed;
  
  float kp = foc.pid_speed.kp;
  float ki = foc.pid_speed.ki;
  float ki_limit = foc.pid_speed.ki_limit;
  
  // 仅在速度模式下削弱低速参数
  if (foc.control.run_mode == FOC_MODE_SPEED_MODE && ABS(foc.angle.mech_speed) < LOW_SPEED_THRESHOLD)
  {
    kp = 0.30f;
    ki = 0.40f;
    ki_limit = 25.0f;
  }
  
  // ★★★ 修改：位置模式下不执行零速处理 ★★★
  if (foc.control.run_mode == FOC_MODE_SPEED_MODE)
  {
    // 仅速度模式下执行零速处理
    if (ABS(foc.control.target_speed) < ZERO_SPEED_THRESHOLD)
    {
      foc.pid_speed.integral = 0.0f;
      foc.current.iq_ref = 0.0f;
      return;      
    }
  }
  
  // 速度环积分计算
  foc.pid_speed.integral += speed_error * ki * foc.timing.speed_loop_ts;
  foc.pid_speed.integral = LIMIT(foc.pid_speed.integral, -ki_limit, ki_limit);
  
  // 微分计算
  float deriv = (speed_error - foc.pid_speed.last_err) / foc.timing.speed_loop_ts;
  foc.pid_speed.last_err = speed_error;
  
  // IQ参考值计算
  float iq_ref = kp * speed_error + foc.pid_speed.integral + foc.pid_speed.kd * deriv;
  
  // 低速电流限幅优化（适配5毫欧采样电阻）
  if (ABS(foc.angle.mech_speed) < LOW_SPEED_THRESHOLD)
    iq_ref = LIMIT(iq_ref, -foc.control.current_limit, foc.control.current_limit);
  else
    iq_ref = LIMIT(iq_ref, -foc.pid_speed.out_limit, foc.pid_speed.out_limit);
  
  // 最终电流限幅
  foc.current.iq_ref = LIMIT(iq_ref, -foc.control.current_limit, foc.control.current_limit);
}


/*============================================================================
位置环控制（方案1收尾加速版）
只优化精确定位段，其他保持不变：
1. 提高精确定位段的kp（从6提高到10）
2. 提高精确定位段的限速（从2.0提高到3.5）
3. 平滑减速段保持不变
4. 保持激进减速，避免反冲
速度
  ^
  |     /--------\
  |    /          \
  |   /            \
  |  /              \
  | /                \
  +-------------------> 位置
     加速  匀速  减速
============================================================================*/
void position_loop(void)
{
  if (foc.control.run_mode != FOC_MODE_POSITION_MODE || foc.motor.encoder_lose_flag)
  {
    return;
  }

  if (foc.control.target_angle == 0.0f)
  {
    foc.control.target_angle = foc.angle.cum_angle;
  }

  float pos_error = foc.control.target_angle - foc.angle.cum_angle;
  pos_error = LIMIT(pos_error, -foc.control.angle_limit, foc.control.angle_limit);
  float abs_error = ABS(pos_error);
  
  float target_speed;
  
  // ★ 调整参数：提高速度，降低减速距离
  float max_speed = 150.0f;      // 提高到150 rad/s
  float decel = 300.0f;          // 降低减速度，让减速更平滑
  
  float decel_distance = (max_speed * max_speed) / (2.0f * decel);
  
  if (abs_error < 0.02f)
  {
    target_speed = pos_error * 5.0f;  // 降低死区增益
    target_speed = LIMIT(target_speed, -3.0f, 3.0f);
  }
  else if (abs_error < decel_distance)
  {
    target_speed = SIGN(pos_error) * sqrtf(2.0f * decel * abs_error);
  }
  else
  {
    target_speed = SIGN(pos_error) * max_speed;
  }
  
  // ★ 降低微分增益
  float deriv = (pos_error - foc.pid_pos.last_err) / foc.timing.angle_loop_ts;
  foc.pid_pos.last_err = pos_error;
  target_speed += foc.pid_pos.kd * deriv * 0.5f;  // 降低D作用
  
  // 积分
  if (abs_error < 0.1f)
  {
    foc.pid_pos.integral += pos_error * foc.pid_pos.ki * foc.timing.angle_loop_ts;
    foc.pid_pos.integral = LIMIT(foc.pid_pos.integral, -foc.pid_pos.ki_limit, foc.pid_pos.ki_limit);
    target_speed += foc.pid_pos.integral;
  }
  else
  {
    foc.pid_pos.integral = 0.0f;
  }
  
  target_speed = LIMIT(target_speed, -foc.pid_pos.out_limit, foc.pid_pos.out_limit);
  
  foc.control.target_speed = target_speed;
}

/*============================================================================*/
/*                              电流采样                                       */
/* 功能：读取ADC采样值，转换为实际电流值，进行滤波处理，同时采样母线电压      */
/* 输入：ADC原始采样值                                                       */
/* 输出：三相电流(ia, ib, ic)、母线电压(vbus)、电流峰峰值/峰值/有效值         */
/* 优化：两级低通滤波 + 滑动窗口峰峰值计算，20kHz采样专用                     */
/*============================================================================*/
void current_sample(void)
{
  // ===================== 1. ADC采样与零点补偿 =====================
  // 读取ADC原始值（U相、W相电流采样通道）
  foc.current.adc_origin[0] =(float)g_adc_a_result;// (float)(PASS0_SAR0->CH[5].unRESULT.stcField.u16RESULT & 0x0FFF);
  foc.current.adc_origin[1] =(float)g_adc_b_result;//(float)(PASS0_SAR0->CH[6].unRESULT.stcField.u16RESULT & 0x0FFF);

  // 应用ADC零点补偿（消除采样偏置），转换为实际电流值
  float iu_raw = (foc.current.adc_origin[0] - foc.current.adc_offset[0]) * ADC_TO_CURRENT;
  float iw_raw = (foc.current.adc_origin[1] - foc.current.adc_offset[1]) * ADC_TO_CURRENT;

  // ===================== 2. 两级低通滤波 =====================
  // 第一级滤波（加强滤波，减少噪声）
  static float iu_filtered = 0, iw_filtered = 0;
  iu_filtered = iu_filtered * 0.90f + iu_raw * 0.10f;
  iw_filtered = iw_filtered * 0.90f + iw_raw * 0.10f;

  // 第二级滤波（加强滤波，减少噪声）
  static float iu_stage2 = 0, iw_stage2 = 0;
  iu_stage2 = iu_stage2 * 0.92f + iu_filtered * 0.08f;
  iw_stage2 = iw_stage2 * 0.92f + iw_filtered * 0.08f;

  // ===================== 3. 三相电流计算 =====================
  // 利用ia+ib+ic=0，推算B相电流
  foc.current.ia = iu_stage2;                      // U相电流
  foc.current.ic = iw_stage2;                      // W相电流
  foc.current.ib = -(iu_stage2 + iw_stage2);       // V相电流

  // ===================== 4. 母线电压采样 =====================
  float vbus_raw =(float)g_adc_c_result* ADC_TO_VOLTAGE;// (float)(PASS0_SAR0->CH[10].unRESULT.stcField.u16RESULT & 0x0FFF) * ADC_TO_VOLTAGE;
  foc.voltage.vbus = foc.voltage.vbus * foc.voltage.vbus_filter_k + vbus_raw * (1 - foc.voltage.vbus_filter_k);

  // ===================== 5. 保护监测 =====================
  foc.protect.phase_current_max = fmaxf(fmaxf(ABS(foc.current.ia), ABS(foc.current.ib)), ABS(foc.current.ic));
  foc.protect.vbus_voltage = foc.voltage.vbus;

  // 注意：电流幅值计算移到park_transform()之后执行
  // 请在foc_update()中调用current_amplitude_calc()
}

/*============================================================================*/
/*                              电流环控制                                     */
/* 功能：双闭环PID控制的内环，精确控制dq轴电流                                */
/* 输入：dq轴参考电流(id_ref, iq_ref)、实际电流(id, iq)                      */
/* 输出：dq轴输出电压(ud, uq)                                                */
/* 特性：带积分限幅、输出限幅，防止积分饱和和过调制                           */
/*============================================================================*/
void current_loop(void)
{
    // 保护逻辑：停机/编码器丢失时，清零输出电压和PID积分项
    if (foc.control.run_mode == FOC_MODE_STOP || foc.motor.encoder_lose_flag)
    {
        foc.voltage.ud = 0.0f;
        foc.voltage.uq = 0.0f;
        foc.pid_current.id_integral = 0.0f;
        foc.pid_current.iq_integral = 0.0f;
        return;
    }
    
    // -------------------------- D轴电流PID控制 --------------------------
    // 计算D轴电流误差（参考值 - 实际值）
    float id_error = foc.current.id_ref - foc.current.id;

    // ⭐ 电流死区（抑制高频振荡，增大死区减少噪声）
    if (ABS(id_error) < 0.10f)
    {
        id_error = 0.0f;
    }

    // 积分项计算（带积分时间ts，实现离散化积分）
    foc.pid_current.id_integral += id_error * foc.pid_current.ki * foc.timing.ts;
    // 积分限幅（防止积分饱和）
    foc.pid_current.id_integral = LIMIT(foc.pid_current.id_integral, 
                                        -foc.pid_current.ki_limit, 
                                        foc.pid_current.ki_limit);
    // 微分项计算（误差变化率）
    float id_deriv = (id_error - foc.pid_current.id_last_err) / foc.timing.ts;
    // 保存本次误差，用于下次微分项计算
    foc.pid_current.id_last_err = id_error;
    // PID输出计算（比例+积分+微分）
    foc.voltage.ud = foc.pid_current.kp * id_error + foc.pid_current.id_integral + foc.pid_current.kd * id_deriv;
    
    // -------------------------- Q轴电流PID控制 --------------------------
    // Q轴为转矩轴，参数与D轴一致，控制电机输出转矩
    float iq_error = foc.current.iq_ref - foc.current.iq;

    // ⭐ 电流死区（抑制高频振荡，增大死区减少噪声）
    if (ABS(iq_error) < 0.10f)
    {
        iq_error = 0.0f;
    }

    foc.pid_current.iq_integral += iq_error * foc.pid_current.ki * foc.timing.ts;
    foc.pid_current.iq_integral = LIMIT(foc.pid_current.iq_integral, 
                                        -foc.pid_current.ki_limit, 
                                        foc.pid_current.ki_limit);
    float iq_deriv = (iq_error - foc.pid_current.iq_last_err) / foc.timing.ts;
    foc.pid_current.iq_last_err = iq_error;
    foc.voltage.uq = foc.pid_current.kp * iq_error + foc.pid_current.iq_integral + foc.pid_current.kd * iq_deriv;
    
    // 输出电压限幅（防止SVPWM过调制）
    foc.voltage.ud = LIMIT(foc.voltage.ud, -foc.pid_current.out_limit, foc.pid_current.out_limit);
    foc.voltage.uq = LIMIT(foc.voltage.uq, -foc.pid_current.out_limit, foc.pid_current.out_limit);
}

/*============================================================================*/
/*                              设置目标角度                                   */
/* 功能：设置位置模式下的目标角度，带角度限幅                                 */
/* 输入：angle - 目标角度（弧度）                                             */
/* 输出：无                                                                   */
/* 特性：自动切换到位置模式，角度限幅防止超程                                 */
/*============================================================================*/
void foc_set_target_angle(float angle)
{
  // 角度限幅后设置目标角度，基于当前累计角度
  foc.control.target_angle = LIMIT(angle, -foc.control.angle_limit, foc.control.angle_limit)+foc.angle.cum_angle;
  // 切换到位置控制模式
  //foc.control.run_mode = FOC_MODE_POSITION_MODE;
}
/*============================================================================*/
/*                    增量式位置设置（相对当前位置±角度）                       */
/* 功能：在当前位置基础上增加/减少指定角度                                     */
/* 参数：angle - 增量角度（rad），正数增加，负数减少                          */
/*       speed - 运动速度（rad/s），传0使用默认参数                           */
/*============================================================================*/
#define POS_NORMAL_OUT_LIMIT      120.0f   // 位置环输出限幅 (rad/s)
#define POS_NORMAL_ACCEL           75.0f   // 正常加速度限制 (rad/s²)
#define POS_HIGH_ACCEL_SCALE        0.6f   // 高速模式加速度比例 = speed * 0.6

void foc_set_target_position_inc(float angle, float speed)
{
  // 1. 安全检查
  if (foc.motor.encoder_lose_flag || foc.control.fault_flag)
    return;

  // 2. 计算新的目标位置
  float new_target = foc.control.target_angle + angle;
  
  // 3. 位置限幅
  float min_limit = foc.angle.origin_angle + foc.angle.min_position;
  float max_limit = foc.angle.origin_angle + foc.angle.max_position;
  
  if (new_target > max_limit) new_target = max_limit;
  else if (new_target < min_limit) new_target = min_limit;

  target_position = new_target;
  foc.control.target_angle = new_target;

  // 4. 设置速度参数
  if (speed > 0)
  {
    float limited_speed = speed;
    if (limited_speed > foc.control.speed_limit)
      limited_speed = foc.control.speed_limit;
    
    foc.pid_pos.out_limit = limited_speed;
    foc.angle.plus_accel_max = limited_speed * POS_HIGH_ACCEL_SCALE;
    foc.angle.minus_accel_max = limited_speed * POS_HIGH_ACCEL_SCALE;
  }
  else
  {
    foc.pid_pos.out_limit = POS_NORMAL_OUT_LIMIT;
    foc.angle.plus_accel_max = POS_NORMAL_ACCEL;
    foc.angle.minus_accel_max = POS_NORMAL_ACCEL;
  }

  // 5. 切换到位置模式
  control_mode = FOC_MODE_POSITION_MODE;
  foc.control.run_mode = FOC_MODE_POSITION_MODE;

  // 6. 重置PID状态
  foc.pid_pos.integral = 0.0f;
  foc.pid_pos.last_err = 0.0f;
  foc.angle.ramped_target_speed = 0.0f;
}

/**
 * @brief 设置相对于原点的目标位置 (增强版: 到位自动恢复)
 * @param relative_angle 相对角度(rad)
 * @param speed 最大转速(rad/s), >0=高速, 0=普通(或用于恢复)
 * @param config 电机配置(含限位)
 */
/* ═══════════════════════════════════════
 * 高速位置模式: 备份与恢复变量
 * ═══════════════════════════════════════ */
uint8_t s_pos_highspeed_flag = 0;          // 高速模式激活标志 (0=正常, 1=高速)
float   s_pos_backup_out_limit = 120.0f;   // 备份: 正常模式的输出限幅
float   s_pos_backup_accel     = 75.0f;    // 备份: 正常模式的加速度限制

/* ═══════════════════════════════════════
 * 位置模式参数 (固定常量, 不是动态备份!)
 * ═══════════════════════════════════════ */

/* ═══════════════════════════════════════
 * 位置模式参数 (固定常量, 不是动态备份!)
 * ═══════════════════════════════════════ */

/* 正常模式参数 (姿态变换用, 柔和) */
#define POS_NORMAL_OUT_LIMIT      120.0f   // 输出限幅 (rad/s)
#define POS_NORMAL_ACCEL           75.0f    // 加速度限制 (rad/s²)

/* 高速模式参数 (弹跳用, 爆发) */
#define POS_HIGH_OUT_LIMIT         500.0f   // 由调用时speed参数决定上限
#define POS_HIGH_ACCEL_SCALE       0.6f     // 加速度 = speed * 0.6

/* 到位检测阈值 */
#define POS_ARRIVED_DEADZONE       0.025f   // 与position_loop死区一致

/**
 * @brief 设置相对目标位置 (支持高速/正常双模式)
 *
 * @param relative_angle  相对角度(rad)
 * @param speed           >0=高速模式(rad/s), 0=正常模式
 * @param config          电机限位配置
 *
 * 高速模式生命周期:
 *   调用(speed>0) → 高速参数生效 → 运动到位 → 自动检测恢复
 *   或再次调用(speed=0) → 立即恢复正常
 */
void foc_set_target_position_relative(float relative_angle, float speed)
{
  // 1. 安全检查
  if (foc.motor.encoder_lose_flag || foc.control.fault_flag)
    return;

  // 2. 计算绝对目标 + 限幅
  float abs_target = foc.angle.origin_angle + relative_angle;
  float min_limit = foc.angle.origin_angle + foc.angle.min_position;  // ← 改这里
  float max_limit = foc.angle.origin_angle + foc.angle.max_position;  // ← 改这里
  
  if (abs_target > max_limit) abs_target = max_limit;
  else if (abs_target < min_limit) abs_target = min_limit;

  target_position = abs_target;
  foc.control.target_angle = abs_target;

  /* ══════════════════════════════════════
   * 3. 模式切换 (★ 核心改动: 用固定常量 ★)
   * ══════════════════════════════════════ */
  if (speed > 0)
  {
    /* ── 进入高速模式 ──*/
    
    float limited_speed = speed;
    if (limited_speed > foc.control.speed_limit)
      limited_speed = foc.control.speed_limit;
    else if (limited_speed < 0.0f)
      limited_speed = 0.0f;

    // 应用高速参数
    foc.pid_pos.out_limit       = limited_speed;
    foc.angle.plus_accel_max    = limited_speed * POS_HIGH_ACCEL_SCALE;
    foc.angle.minus_accel_max   = limited_speed * POS_HIGH_ACCEL_SCALE;
    
    s_pos_highspeed_flag = 1;   // 标记高速激活
  }
  else
  {
    /* ── 恢复正常模式 (★ 直接写固定常量, 不依赖备份! ★) ──*/
    
    foc.pid_pos.out_limit       = POS_NORMAL_OUT_LIMIT;    // 固定值120
    foc.angle.plus_accel_max    = POS_NORMAL_ACCEL;        // 固定值75
    foc.angle.minus_accel_max   = POS_NORMAL_ACCEL;
    
    s_pos_highspeed_flag = 0;   // 清除标志   
  }

  // 4. 切换到位置模式
  control_mode = FOC_MODE_POSITION_MODE;
  foc.control.run_mode = FOC_MODE_POSITION_MODE;

  // 5. 重置残留参数
  foc.pid_pos.integral          = 0.0f;
  foc.pid_pos.last_err          = 0.0f;
  foc.angle.ramped_target_speed = 0.0f;
}


void foc_set_target_position_relative2(float relative_angle, float speed)
{
  // 1. 安全检查
  if (foc.motor.encoder_lose_flag || foc.control.fault_flag)
    return;

  // 2. 计算绝对目标 + 限幅
  float abs_target = foc.angle.cum_angle + relative_angle;
//  float min_limit = foc.angle.origin_angle + foc.angle.min_position;  // ← 改这里
//  float max_limit = foc.angle.origin_angle + foc.angle.max_position;  // ← 改这里
//  
//  if (abs_target > max_limit) abs_target = max_limit;
//  else if (abs_target < min_limit) abs_target = min_limit;

  target_position = abs_target;
  foc.control.target_angle = abs_target;

  /* ══════════════════════════════════════
   * 3. 模式切换 (★ 核心改动: 用固定常量 ★)
   * ══════════════════════════════════════ */
  if (speed > 0)
  {
    /* ── 进入高速模式 ──*/
    
    float limited_speed = speed;
    if (limited_speed > foc.control.speed_limit)
      limited_speed = foc.control.speed_limit;
    else if (limited_speed < 0.0f)
      limited_speed = 0.0f;

    // 应用高速参数
    foc.pid_pos.out_limit       = limited_speed;
    foc.angle.plus_accel_max    = limited_speed * POS_HIGH_ACCEL_SCALE;
    foc.angle.minus_accel_max   = limited_speed * POS_HIGH_ACCEL_SCALE;
    
    s_pos_highspeed_flag = 1;   // 标记高速激活
  }
  else
  {
    /* ── 恢复正常模式 (★ 直接写固定常量, 不依赖备份! ★) ──*/
    
    foc.pid_pos.out_limit       = POS_NORMAL_OUT_LIMIT;    // 固定值120
    foc.angle.plus_accel_max    = POS_NORMAL_ACCEL;        // 固定值75
    foc.angle.minus_accel_max   = POS_NORMAL_ACCEL;
    
    s_pos_highspeed_flag = 0;   // 清除标志   
  }

  // 4. 切换到位置模式
  control_mode = FOC_MODE_POSITION_MODE;
  foc.control.run_mode = FOC_MODE_POSITION_MODE;

  // 5. 重置残留参数
  foc.pid_pos.integral          = 0.0f;
  foc.pid_pos.last_err          = 0.0f;
  foc.angle.ramped_target_speed = 0.0f;
}

/*============================================================================*/
/*                              设置目标速度                                   */
/* 功能：设置速度模式下的目标速度，带速度限幅                                 */
/* 输入：speed - 目标速度（rad/s）                                            */
/* 输出：无                                                                   */
/* 特性：自动切换到速度模式，速度限幅防止超速                                 */
/*============================================================================*/
void foc_set_target_speed(float speed)
{
  // 速度限幅后设置目标速度
  foc.control.target_speed = LIMIT(speed, -foc.control.speed_limit, foc.control.speed_limit);
}

/*============================================================================*/
/*                              设置位置环PID参数                              */
/* 功能：动态调整位置环PID参数，支持在线调试                                  */
/* 输入：kp-比例系数, ki-积分系数, kd-微分系数, out_limit-输出限幅            */
/* 输出：无                                                                   */
/* 应用场景：不同负载/速度下，动态调整PID参数以优化控制性能                   */
/*============================================================================*/
void foc_set_pos_pid(float kp, float ki, float kd, float out_limit)
{
  foc.pid_pos.kp = kp;
  foc.pid_pos.ki = ki;
  foc.pid_pos.kd = kd;
  foc.pid_pos.out_limit = out_limit;
}


/**
 * @brief 设置FOC运行模式（安全、原子化切换）
 * @param mode  目标运行模式（foc_run_mode_E枚举值）
 * @retval uint8_t 执行结果：
 *         0 - 模式切换成功
 *         1 - 模式参数无效
 *         2 - 编码器故障，无法切换到闭环模式
 *         3 - 系统故障未清除，禁止切换模式
 * 核心特性：
 *  1. 安全校验：先检查模式有效性、编码器状态、故障状态
 *  2. 原子化切换：关中断切换模式，避免并发问题
 *  3. 模式重置：根据目标模式重置对应参数，避免历史值干扰
 */
uint8_t foc_set_run_mode(foc_run_mode_e mode)
{
    // ============== 第一步：安全校验 ==============
    // 1. 校验模式参数有效性
    if (mode >= FOC_MODE_MAX)
    {
        return 1; // 模式无效
    }

    // 2. 校验系统故障状态（故障未清除时，仅允许切换到停止模式）
    if (foc.control.fault_flag && (mode != FOC_MODE_STOP))
    {
        return 3; // 故障未清除，禁止切换到闭环模式
    }

    // 3. 校验编码器状态（所有闭环模式都需要有效编码器反馈）
    if (mode != FOC_MODE_STOP && mode != FOC_MODE_CALIBRATION && foc.motor.encoder_lose_flag)
    {
        return 2; // 编码器丢失，无法切换到闭环模式
    }

    // 4. 带载启动前校验CAN通信状态（位置/速度模式需要CAN就绪）
    extern uint8_t FOC_CAN_IsReady(void);
    if (mode == FOC_MODE_POSITION_MODE || mode == FOC_MODE_SPEED_MODE)
    {
        if (!FOC_CAN_IsReady())
        {
            return 4; // CAN未就绪，禁止带载启动
        }
    }

    // ============== 第二步：原子化切换模式 ==============
    __disable_irq(); // 关中断，保证模式切换原子性

    static foc_run_mode_e last_mode = FOC_MODE_STOP;
    foc_run_mode_e old_mode = last_mode;

    control_mode = mode;
    foc.control.run_mode = mode;
    last_mode = mode;

    __enable_irq(); // 开中断

    // ============== 第三步：模式切换后重置关键参数 ==============
    switch (mode)
    {
        case FOC_MODE_STOP:
            // 停止模式：清零所有目标值和积分
            foc.control.target_speed = 0.0f;
            foc.control.target_angle = foc.angle.cum_angle;
            foc.angle.ramped_target_speed = 0.0f;
            foc.pid_speed.integral = 0.0f;
            foc.pid_pos.integral = 0.0f;
            foc.current.iq_ref = 0.0f;
            foc.current.id_ref = 0.0f;
            foc.torque.target_torque = 0.0f;
            foc.vmc.equilibrium = foc.angle.cum_angle;
            break;

        case FOC_MODE_SPEED_MODE:
            // 速度模式：清零位置环积分，斜坡速度继承当前速度
            if (old_mode != FOC_MODE_SPEED_MODE)
            {
                foc.pid_pos.integral = 0.0f;
                foc.pid_speed.integral = 0.0f;
                foc.angle.ramped_target_speed = foc.angle.mech_speed;
                if (old_mode == FOC_MODE_STOP)
                {
                    foc.control.target_speed = 0.0f;
                }
            }
            break;

        case FOC_MODE_POSITION_MODE:
            // 位置模式：清零速度环积分，目标位置设为当前位置
            if (old_mode != FOC_MODE_POSITION_MODE)
            {
                foc.pid_speed.integral = 0.0f;
                foc.pid_pos.integral = 0.0f;
                foc.pid_pos.last_err = 0.0f;
                foc.angle.ramped_target_speed = 0.0f;
                if (old_mode == FOC_MODE_STOP)
                {
                    foc.control.target_angle = foc.angle.cum_angle;
                }
            }
            break;

        case FOC_MODE_CALIBRATION:
            // 校准模式：清零所有积分和电流参考
            foc.pid_speed.integral = 0.0f;
            foc.pid_pos.integral = 0.0f;
            foc.current.iq_ref = 0.0f;
            foc.current.id_ref = 0.0f;
            foc.calibration.calib_state = 0;
            foc.calibration.calib_progress = 0;
            break;

        case FOC_MODE_MIT_MODE:
            // MIT模式：清零积分，初始化MIT参数
            if (old_mode != FOC_MODE_MIT_MODE)
            {
                foc.pid_speed.integral = 0.0f;
                foc.pid_pos.integral = 0.0f;
                foc.current.iq_ref = 0.0f;
                foc.current.id_ref = 0.0f;
                foc.angle.ramped_target_speed = 0.0f;
                foc.mit.target_pos = foc.angle.cum_angle;
                foc.mit.target_vel = 0.0f;
                foc.mit.target_torque = 0.0f;
                foc.mit.kp = 10.0f;
                foc.mit.kd = 0.5f;
            }
            break;

        case FOC_MODE_TORQUE_MODE:
            // 扭矩模式：清零积分，初始化扭矩参数
            if (old_mode != FOC_MODE_TORQUE_MODE)
            {
                foc.pid_speed.integral = 0.0f;
                foc.pid_pos.integral = 0.0f;
                foc.current.iq_ref = 0.0f;
                foc.current.id_ref = 0.0f;
                foc.torque.target_torque = 0.0f;
                foc.torque.torque_constant = 0.23f;
                foc.torque.max_torque = 2.0f;
            }
            break;

        case FOC_MODE_VMC_MODE:
            // VMC模式：清零积分，初始化虚拟模型参数
            if (old_mode != FOC_MODE_VMC_MODE)
            {
                foc.pid_speed.integral = 0.0f;
                foc.pid_pos.integral = 0.0f;
                foc.current.iq_ref = 0.0f;
                foc.current.id_ref = 0.0f;
                foc.vmc.stiffness = 5.0f;
                foc.vmc.damping = 0.5f;
                foc.vmc.equilibrium = foc.angle.cum_angle;
                foc.vmc.feedforward = 0.0f;
                foc.vmc.stiffness_min = 1.0f;
                foc.vmc.stiffness_max = 20.0f;
            }
            break;

        default:
            return 1;
    }

    // ============== 第四步：返回成功 ==============
    return 0;
}



/*============================================================================*/
/*                              保护检查                                       */
/* 功能：实时监测电机状态，触发过流/过压/欠压/编码器丢失/通信超时保护         */
/* 输入：无                                                                   */
/* 输出：设置故障标记、故障码，停机并输出故障信息                             */
/* 优先级：编码器丢失 > 过流 > 过压/欠压 > 通信超时                           */
/*============================================================================*/
void protect_check(void)
{
  // 先清空旧故障信息
  memset(fault_info, 0, sizeof(fault_info));
  
  // 编码器丢失保护（最高优先级）
  if (foc.motor.encoder_lose_flag)
  {
    foc.control.fault_flag = true;
    foc.control.fault_code |= (1ULL << 3); // 置位编码器故障码
    foc.control.run_mode = FOC_MODE_STOP;
    foc_duty_set(0.0f, 0.0f, 0.0f);
    snprintf(fault_info, sizeof(fault_info), "Encoder Lost");
    return;
  }
  
  // 过流保护（次高优先级）
  if (foc.protect.phase_current_max > foc.protect.over_current_th)
  {
    foc.control.fault_flag = true;
    foc.control.fault_code |= (1ULL << 0); // 置位过流故障码
    foc.control.run_mode = FOC_MODE_STOP;
    foc_duty_set(0.0f, 0.0f, 0.0f);
    // 临时屏蔽Pa205警告（仅作用于后续一行/代码块）
    #pragma diag_suppress=Pa205
    snprintf(fault_info, sizeof(fault_info), "Over Current: %.2fA", foc.protect.phase_current_max);
    return;
  }
  
  // 电压保护（需确保电压已有效采样）
  if (foc.voltage.vbus > 0.1f)
  {
    // 过压保护
    if (foc.voltage.vbus > foc.protect.over_voltage_th)
    {
      foc.control.fault_flag = true;
      foc.control.fault_code |= (1ULL << 1);
      foc.control.run_mode = FOC_MODE_STOP;
      foc_duty_set(0.0f, 0.0f, 0.0f);      

      snprintf(fault_info, sizeof(fault_info), "Over Voltage: %.2fV", foc.voltage.vbus);
    }
    // 欠压保护
    else if (foc.voltage.vbus < foc.protect.under_voltage_th)
    {
      foc.control.fault_flag = true;
      foc.control.fault_code |= (1ULL << 2);
      foc.control.run_mode = FOC_MODE_STOP;
      foc_duty_set(0.0f, 0.0f, 0.0f);      

      snprintf(fault_info, sizeof(fault_info), "Under Voltage: %.2fV", foc.voltage.vbus);
    }
  }
  
  // 通信超时保护
  if (foc.timing.comm_timeout_enable_flag && 
      (foc.control.run_mode == FOC_MODE_SPEED_MODE || foc.control.run_mode == FOC_MODE_POSITION_MODE) &&
        foc.timing.comm_timeout_time > foc.timing.comm_timeout_th)
  {
    foc.control.fault_flag = true;
    foc.control.fault_code |= (1ULL << 4);
    //foc.control.run_mode = FOC_MODE_STOP;
    snprintf(fault_info, sizeof(fault_info), "Comm Timeout");
  }
}


#pragma diag_suppress=Pa205

void foc_measure_adc_offset(void)
{
  lq_printf("\n [INIT] Measuring ADC offset...");
  
  int sum_u = 0, sum_w = 0;
  
  sys_time_delay_ms(100);
  
  for (int i = 0; i < 100; i++)
  {
    PASS0_SAR0->CH[5].unTR_CMD.u32Register = 0x01;
    while (PASS0_SAR0->CH[5].unRESULT.stcField.u1VALID_MIR == 0);
    sum_u += PASS0_SAR0->CH[5].unRESULT.stcField.u16RESULT & 0x0FFF;
    
    PASS0_SAR0->CH[6].unTR_CMD.u32Register = 0x01;
    while (PASS0_SAR0->CH[6].unRESULT.stcField.u1VALID_MIR == 0);
    sum_w += PASS0_SAR0->CH[6].unRESULT.stcField.u16RESULT & 0x0FFF;
    
    sys_time_delay_ms(1);
  }
  
  foc.current.adc_offset[0] = (float)sum_u / 100.0f;  // 强制转float
  foc.current.adc_offset[1] = (float)sum_w / 100.0f;  

  
  // ★ 使用 %.1f 格式打印浮点数
  lq_printf("\n [INIT] ADC Offset: U=%.1f, W=%.1f", 
            foc.current.adc_offset[0], 
            foc.current.adc_offset[1]);
}


//

