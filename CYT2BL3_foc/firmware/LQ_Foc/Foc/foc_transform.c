
/*
*******************************************************************************
* @file      foc_transform.c
* @brief     FOC 坐标变换与核心算法实现文件
* @author    chiusir@vip.163.com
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


// 故障信息缓冲区（存储故障描述字符串）
char fault_info[64] = {0};
// 电机校准结果：0-成功，非0-失败
uint8_t calibration_result = 0;

// 正弦查表数组（预计算0~2π的正弦值，提升运算效率）
static float sin_table[FOC_SIN_TABLE_SIZE];


/*============================================================================*/
/*                              编码器更新                                     */
/* 功能：读取AS5047P磁编码器数据，计算原始角度和累计角度（支持多圈）          */
/* 输入：无                                                                   */
/* 输出：raw_angle(单圈原始角度), cum_angle(多圈累计角度)                     */
/* 特性：支持编码器方向反转、零偏补偿，处理多圈计数溢出                       */
/*============================================================================*/
void as5047p_update(float *raw_angle, float *cum_angle)
{
  // AS5047P读取地址（全角度读取）
  const static uint16_t addr = 0xFFFF;
  // 编码器原始数据转弧度系数（16384分辨率→2π弧度）
  static float data_to_radian = PI2 / 16384;
  // 上一次角度值（用于计算角度增量）
  static float last_angle = 0.0f;
  // 多圈计数（处理编码器360°溢出）
  static int32_t round_count = 0;
  // 初始化标记（首次运行时初始化参数）
  static bool initialized = false;
  
  // 编码器丢失保护：直接清零角度
  if (foc.motor.encoder_lose_flag)
  {
    *raw_angle = 0.0f;
    *cum_angle = 0.0f;
    return;
  }
  
  // 读取编码器原始数据（SPI通信），屏蔽高2位（状态位）
  uint16_t raw_data = as5047p_scb3_read_data(addr) & 0x3FFF;
  // 转换为弧度值（单圈0~2π）
  float rawAngle = data_to_radian * (float)raw_data;
  
  // 首次初始化：设置初始值，避免首次角度突变
  if (!initialized)
  {
    initialized = true;
    round_count = 0;
    last_angle = rawAngle;
    *raw_angle = rawAngle;
    *cum_angle = rawAngle - foc.motor.encoder_angle_offset; // 零偏补偿
    return;
  }
  
  // 计算角度增量（当前角度 - 上一次角度）
  float delta = rawAngle - last_angle;
  last_angle = rawAngle;
  
  // 处理多圈计数：检测角度跳变（超过π视为跨圈）
  if (delta > PI)          // 逆时针跨圈（角度从360→0）
    round_count -= 1;
  else if (delta < -PI)    // 顺时针跨圈（角度从0→360）
    round_count += 1;
  
  // 更新角度值（带零偏补偿）
  *raw_angle = rawAngle;
  *cum_angle = PI2 * round_count + rawAngle - foc.motor.encoder_angle_offset;
  
  // 编码器方向反转（硬件安装方向相反时使用）
  if (foc.motor.encoder_dir_reverse)
  {
    *cum_angle = -(*cum_angle);
    *raw_angle = PI2 - fmodf(*raw_angle, PI2);
  }
}

/*============================================================================*/
/*                              清除故障状态                                   */
/* 功能：清除所有故障标记，重置故障码和通信超时计时                           */
/* 输入：无                                                                   */
/* 输出：无                                                                   */
/* 特性：故障清除后，电机进入停机状态，需重新启动                             */
/*============================================================================*/
void foc_clear_fault(void)
{
  // 清零故障标记和故障码
  foc.control.fault_flag = false;
  foc.control.fault_code = 0;
  // 故障清除后默认停机
  foc.control.run_mode = FOC_MODE_STOP;
  // 清空故障信息缓冲区
  memset(fault_info, 0, sizeof(fault_info));
  
  // 重置通信超时计时
  foc.timing.comm_timeout_time = 0.0f;
}

/*============================================================================*/
/*                              扭矩环控制                                      */
/* 功能：扭矩闭环控制，直接输出IQ参考值到电流环                                  */
/* 执行频率：1000Hz（速度环同频）                                              */
/*============================================================================*/
void torque_loop(void)
{
  // ==================== 模式检查 ====================
  if (foc.control.run_mode != FOC_MODE_TORQUE_MODE)
    return;
  
  // ==================== 故障保护 ====================
  if (foc.motor.encoder_lose_flag || foc.control.fault_flag)
  {
    foc.current.iq_ref = 0.0f;
    foc.current.id_ref = 0.0f;
    return;
  }
  
  // ==================== 速度限制保护 ====================
  // 扭矩模式下也需要速度限制，防止电机无限加速
  float speed_limit = foc.control.speed_limit;
  if (foc.angle.mech_speed > speed_limit || foc.angle.mech_speed < -speed_limit)
  {
    // 超过速度限制时，降低扭矩输出
    float speed_ratio = fabsf(foc.angle.mech_speed) / speed_limit;
    float torque_limit = foc.control.target_torque / speed_ratio;
    foc.control.target_torque = LIMIT(torque_limit, -foc.torque.max_torque, foc.torque.max_torque);
  }
  
  // ==================== 获取扭矩常数 ====================
  float torque_constant = foc.torque.torque_constant;
  if (torque_constant <= 0.0f)
    torque_constant = 0.05f;  // 默认值 0.05 N·m/A
  
  // ==================== 计算目标电流 ====================
  // iq = torque / Kt
  float iq_target = foc.control.target_torque / torque_constant;
  
  // ==================== 电流限幅 ====================
  float current_limit = foc.control.current_limit;
  iq_target = LIMIT(iq_target, -current_limit, current_limit);
  
  // ==================== 电流平滑（防止突变）================
  static float last_iq_ref = 0.0f;
  static uint32_t last_timestamp = 0;
  
  // 计算时间差
  uint32_t current_timestamp = foc.timing.timestamp;
  float dt = (float)(current_timestamp - last_timestamp) / FOC_MAIN_FREQ;
  if (dt <= 0.0f || dt > 1.0f)
    dt = 0.001f;  // 默认1ms
  
  // 最大电流变化率：50 A/s（可根据需要调整）
  float max_slew_rate = 50.0f;
  float max_delta = max_slew_rate * dt;
  
  float iq_diff = iq_target - last_iq_ref;
  if (ABS(iq_diff) > max_delta)
  {
    iq_target = last_iq_ref + SIGN(iq_diff) * max_delta;
  }
  last_iq_ref = iq_target;
  last_timestamp = current_timestamp;
  
  // ==================== 输出电流参考值 ====================
  foc.current.iq_ref = iq_target;
  foc.current.id_ref = 0.0f;  // d轴保持为零（最大扭矩因子）
  
  // ==================== 更新实际扭矩估算 ====================
  foc.control.actual_torque = foc.current.iq * torque_constant;
  
  // ==================== 速度限制（可选保护）================
  // 如果需要限制扭矩模式下的最大速度，可以在这里添加
  float max_speed = foc.control.speed_limit;
  if (ABS(foc.angle.mech_speed) > max_speed && max_speed > 0.0f)
  {
    // 速度超限时，逐渐减小扭矩输出
    float speed_ratio = max_speed / ABS(foc.angle.mech_speed);
    foc.current.iq_ref *= speed_ratio;
  }
}
/*============================================================================*/
/*                          设置目标扭矩                                        */
/* 功能：设置扭矩模式下的目标扭矩值，带限幅和保护                              */
/*============================================================================*/
void foc_set_target_torque(float torque)
{
  // 获取最大扭矩限制
  float max_torque = foc.torque.max_torque;
  if (max_torque <= 0.0f)
    max_torque = 2.0f;  // 默认最大扭矩 2 N·m
  
  // 获取扭矩常数（用于范围校验）
  float torque_constant = foc.torque.torque_constant;
  if (torque_constant <= 0.0f)
    torque_constant = 0.05f;
  
  // 计算最大允许扭矩（基于电流限制）
  float max_torque_from_current = foc.control.current_limit * torque_constant;
  if (max_torque > max_torque_from_current)
    max_torque = max_torque_from_current;
  
  // 限幅
  float target_torque = LIMIT(torque, -max_torque, max_torque);
  
  // 死区处理（避免小扭矩时的抖动）
  float dead_zone = 0.01f;  // 0.01 N·m 死区
  if (ABS(target_torque) < dead_zone)
    target_torque = 0.0f;
  
  foc.control.target_torque = target_torque;
}
/*============================================================================*/
/*                          设置扭矩常数                                        */
/* 功能：设置电机扭矩常数 Kt (N·m/A)                                          */
/* 注意：Kt 是电机固有参数，需根据实际电机规格书设置                            */
/*============================================================================*/
void foc_set_torque_constant(float kt)
{
  if (kt > 0.0f && kt < 10.0f)  // 合理范围校验（最大10 N·m/A）
  {
    foc.torque.torque_constant = kt;
    
    // 自动更新最大扭矩
    foc.torque.max_torque = kt * foc.control.current_limit;
  }
}
/*============================================================================*/
/*                          获取当前扭矩                                        */
/* 功能：获取电机当前估算扭矩                                                  */
/*============================================================================*/
float foc_get_actual_torque(void)
{
  return foc.control.actual_torque;
}

/*============================================================================*/
/*                          初始化扭矩模式参数                                  */
/* 功能：初始化扭矩模式所需参数，可在 foc_init() 中调用                         */
/*============================================================================*/
void foc_torque_mode_init(void)
{
  foc.torque.torque_constant = 0.05f;  // 默认值，可根据实际电机修改
  foc.torque.max_torque = 2.0f;         // 默认最大值
  foc.control.target_torque = 0.0f;      // 初始目标扭矩
  foc.control.actual_torque = 0.0f;     // 初始实际扭矩
}


/*============================================================================*/
/*                              正弦查表初始化                                 */
/* 功能：预计算0~2π范围内的正弦值并存储到查表数组，避免实时计算sin函数        */
/* 优化点：将浮点运算从实时控制中剥离，提升FOC控制环执行效率                  */
/*============================================================================*/
void init_sin_table(void)
{
    // 遍历整个查表数组，计算每个索引对应的弧度值和正弦值
    for (uint32_t i = 0; i < FOC_SIN_TABLE_SIZE; i++)
    {
        // 计算当前索引对应的弧度值（0~2π均匀分布）
        float rad = PI2 * (float)i / (float)FOC_SIN_TABLE_SIZE;
        // 计算正弦值并存储（使用快速浮点正弦函数sinf）
        sin_table[i] = sinf(rad);
    }
}

/*============================================================================*/
/*                              查表计算正弦                                   */
/* 功能：通过查表+线性插值的方式快速计算任意角度的正弦值                      */
/* 输入：angle - 输入角度（弧度）                                             */
/* 输出：插值后的正弦值                                                       */
/* 精度：通过线性插值保证查表精度，误差<0.1%                                 */
/*============================================================================*/
float get_table_sin(float angle)
{
    // 角度归一化到0~2π范围（处理负角度和超过2π的情况）
    angle = fmodf(angle, PI2);
    if (angle < 0.0f)
    {
        angle += PI2;
    }

    // 计算角度在查表数组中的位置（浮点型索引）
    float pos = angle * (float)FOC_SIN_TABLE_SIZE / PI2;
    // 获取整数索引（查表的基准位置）
    uint32_t index = (uint32_t)pos;
    // 计算小数部分（用于线性插值）
    float frac = pos - (float)index;

    // 计算下一个索引（处理数组边界，循环查表）
    uint32_t index_next = (index + 1) % FOC_SIN_TABLE_SIZE;

    // 线性插值计算最终正弦值（提升查表精度）
    float sin_val = (1.0f - frac) * sin_table[index] + frac * sin_table[index_next];

    return sin_val;
}

/*============================================================================*/
/*                              查表计算余弦                                   */
/* 功能：利用sin(θ+π/2)=cosθ的数学关系，复用正弦查表函数计算余弦值            */
/* 输入：angle - 输入角度（弧度）                                             */
/* 输出：对应的余弦值                                                         */
/* 优势：无需单独维护余弦查表数组，节省内存                                   */
/*============================================================================*/
float get_table_cos(float angle)
{
    // 余弦转正弦：cosθ = sin(θ + π/2)
    float cos_angle = angle + PI1_2;
    return get_table_sin(cos_angle);
}

/*============================================================================*/
/*                              Clarke变换                                     */
/* 功能：将三相静止坐标系(ABC)的电流转换为两相静止坐标系(αβ)的电流           */
/* 输入：foc.current.ia, foc.current.ib（三相电流中的A、B相）                 */
/* 输出：foc.current.ialpha, foc.current.ibeta（αβ轴电流）                   */
/* 简化：利用ia+ib+ic=0，仅需采样两相电流即可计算，降低硬件成本               */
/*============================================================================*/
void clarke_transform(void)
{

    // α轴电流 = A相电流（Clarke变换简化形式） 等幅值变换
    foc.current.ialpha = foc.current.ia;
    // β轴电流计算（基于Clarke变换矩阵，利用ic=-ia-ib简化）
    foc.current.ibeta = (foc.current.ia + 2.0f * foc.current.ib) / SQRT3;
}

/*============================================================================*/
/*                              Park变换                                       */
/* 功能：将两相静止坐标系(αβ)的电流转换为两相旋转坐标系(dq)的电流            */
/* 输入：αβ轴电流、电角度的正余弦值                                          */
/* 输出：dq轴电流（id-励磁电流，iq-转矩电流）                                */
/* 核心：实现FOC控制的关键变换，将交流量转换为直流量便于PID控制               */
/*============================================================================*/
void park_transform(void)
{
    // 获取电角度的正余弦值（提前查表计算，提升效率）
    float sin_theta = foc.current.el_angle_sin;
    float cos_theta = foc.current.el_angle_cos;
    
    // d轴电流计算（直轴，励磁分量）
    foc.current.id = foc.current.ialpha * cos_theta + foc.current.ibeta * sin_theta;
    // q轴电流计算（交轴，转矩分量）
    foc.current.iq = -foc.current.ialpha * sin_theta + foc.current.ibeta * cos_theta;
}

/*============================================================================*/
/*                              SVPWM调制                                      */
/* 功能：将dq轴电压转换为三相PWM占空比，实现电机的电压空间矢量控制            */
/* 输入：dq轴电压(ud, uq)、母线电压(vbus)、电角度                            */
/* 输出：三相PWM占空比(ua, ub, uc)，并通过foc_duty_set输出                   */
/* 优化：低速调制深度缩放、过调制保护，提升低速性能和系统稳定性               */
/*============================================================================*/
void svpwm_calc(void)
{
    // 保护逻辑：停机/编码器丢失时，PWM占空比清零
    if (foc.control.run_mode == FOC_MODE_STOP || foc.motor.encoder_lose_flag)
    {
        foc_duty_set(0.0f, 0.0f, 0.0f);
        return;
    }
    
    // -------------------------- 反Park变换 --------------------------
    // 将dq轴电压转换回αβ轴电压（旋转坐标系→静止坐标系）
    float sin_theta = foc.current.el_angle_sin;
    float cos_theta = foc.current.el_angle_cos;
    foc.voltage.ualpha = foc.voltage.ud * cos_theta - foc.voltage.uq * sin_theta;
    foc.voltage.ubeta = foc.voltage.ud * sin_theta + foc.voltage.uq * cos_theta;
    
    // 低速调制深度缩放（提升低速运行稳定性，减少转矩脉动）
    float modulation_scale = 1.0f;
    if (ABS(foc.angle.mech_speed) < LOW_SPEED_THRESHOLD)
        modulation_scale = 0.7f;
    
    // -------------------------- 电压矢量计算 --------------------------
    // 计算参考电压矢量幅值（带低速缩放）
    float Vref = sqrtf(foc.voltage.ualpha * foc.voltage.ualpha + foc.voltage.ubeta * foc.voltage.ubeta) * modulation_scale;
    // 计算电压矢量角度（αβ坐标系下）
    float angle = atan2f(foc.voltage.ubeta, foc.voltage.ualpha);
    if (angle < 0.0f)
        angle += PI2;
    
    // -------------------------- 扇区判断 --------------------------
    // 将0~2π的角度划分为6个扇区（每个扇区60°）
    foc.voltage.svpwm_sector = (uint8_t)(angle * 3.0f / PI);
    if (foc.voltage.svpwm_sector >= 6)
        foc.voltage.svpwm_sector = 5;
    
    // -------------------------- 占空比计算 --------------------------
    // 计算扇区内的相对角度
    float angle_s = angle - foc.voltage.svpwm_sector * PI / 3.0f;
    // 计算调制比（参考电压/母线电压）
    float modulation = Vref / foc.voltage.vbus;
    
    // 过调制保护（不同速度段采用不同限幅，兼顾动态响应和稳定性）
    if (ABS(foc.angle.mech_speed) < LOW_SPEED_THRESHOLD)
        modulation = LIMIT(modulation, 0.0f, 0.8f);  // 低速限幅更严格
    else
        modulation = LIMIT(modulation, 0.0f, 0.95f); // 高速可接近过调制
    
    // 计算基本矢量作用时间
    float Ts = foc.timing.ts;                      // PWM周期
    float K = Ts * SQRT3 * modulation;             // 比例系数
    float T1 = K * sinf(PI/3 - angle_s);           // 非零矢量1作用时间
    float T2 = K * sinf(angle_s);                  // 非零矢量2作用时间
    
    // 占空比限幅（防止矢量作用时间超过PWM周期）
    if (T1 + T2 > Ts)
    {
        float scale = Ts / (T1 + T2);
        T1 *= scale;
        T2 *= scale;
    }
    
    // 计算零矢量作用时间（T0 = Ts - T1 - T2）
    float T0 = Ts - T1 - T2;
    float T0_2 = T0 * 0.5f;                        // 零矢量均分，减少谐波
    
    // -------------------------- 扇区占空比分配 --------------------------
    // 根据不同扇区，分配三相PWM的导通时间（七段式SVPWM）
    float Ta, Tb, Tc;
    switch (foc.voltage.svpwm_sector)
    {
    case 0: Ta = T1+T2+T0_2; Tb = T2+T0_2; Tc = T0_2; break;
    case 1: Ta = T1+T0_2; Tb = T1+T2+T0_2; Tc = T0_2; break;
    case 2: Ta = T0_2; Tb = T1+T2+T0_2; Tc = T2+T0_2; break;
    case 3: Ta = T0_2; Tb = T1+T0_2; Tc = T1+T2+T0_2; break;
    case 4: Ta = T2+T0_2; Tb = T0_2; Tc = T1+T2+T0_2; break;
    case 5: Ta = T1+T2+T0_2; Tb = T0_2; Tc = T1+T0_2; break;
    default: Ta = T0_2; Tb = T0_2; Tc = T0_2; break;
    }
    
    // 转换为占空比（0~1）并输出到PWM模块
    foc.voltage.ua = Ta / Ts;
    foc.voltage.ub = Tb / Ts;
    foc.voltage.uc = Tc / Ts;
    foc_duty_set(foc.voltage.ua, foc.voltage.ub, foc.voltage.uc);
}

/*============================================================================*/
/*                              电角度转换                                     */
/* 功能：将机械角度转换为电角度，计算关节角度/速度，为上位控制提供数据        */
/* 输入：机械角度、极对数、减速比等参数                                       */
/* 输出：电角度、电角速度、关节角度、关节速度                                 */
/* 特性：支持关节输出方向反转，数据归一化到合理范围                           */
/*============================================================================*/
void el_angle_conversion(void)
{
  // 机械角度归一化到0~2π（单圈角度）
  foc.angle.mech_angle = fmodf(foc.angle.raw_angle, PI2);
  if (foc.angle.mech_angle < 0.0f)
    foc.angle.mech_angle += PI2;
  
  // 计算电角度（机械角度×极对数 - 电角度零偏）
  float el_angle_tmp = foc.angle.mech_angle * foc.motor.pole_pairs - foc.motor.el_angle_offset;
  el_angle_tmp = fmodf(el_angle_tmp, PI2); // 归一化到0~2π
  if (el_angle_tmp < 0.0f)
    el_angle_tmp += PI2;
  
  foc.angle.el_angle = el_angle_tmp;
  
  // 电角速度 = 机械角速度 × 极对数
  foc.angle.elec_speed = foc.angle.mech_speed * foc.motor.pole_pairs;
  
  // 计算sin/cos用于Park变换
  foc.current.el_angle_sin = get_table_sin(foc.angle.el_angle);
  foc.current.el_angle_cos = get_table_cos(foc.angle.el_angle);
  
  // 计算关节角度（累计机械角度 / 减速比）
  foc.joint.joint_angle = foc.angle.cum_angle / foc.joint.reduction_ratio;
  if (foc.joint.joint_output_reversal)
    foc.joint.joint_angle = -foc.joint.joint_angle;
  
  // 计算关节速度（机械速度 / 减速比）
  foc.joint.joint_speed = foc.angle.mech_speed / foc.joint.reduction_ratio;
  if (foc.joint.joint_output_reversal)
    foc.joint.joint_speed = -foc.joint.joint_speed;
}

/**
 * @brief 电流幅值计算函数（必须在Park变换之后调用）
 * @note  使用DQ坐标系的I_d和I_q计算电流幅值
 *        优点：无需窗口，实时性最好，这是FOC的标准做法
 */
void current_amplitude_calc(void)
{
  // ===================== 电流幅值计算（基于DQ坐标系）=====================
  // 原理：Park变换后，I_d和I_q是直流分量（稳态时）
  //       电流幅值 = sqrt(I_d² + I_q²)

  // 计算电流峰值
  foc.current.peak = sqrtf(foc.current.id * foc.current.id + foc.current.iq * foc.current.iq);

  // 计算电流有效值（RMS）
  foc.current.rms = foc.current.peak * 0.7071f;

  // 计算电流峰峰值
  foc.current.pp = foc.current.peak * 2.0f;
}


#pragma diag_suppress=Pa205
/*============================================================================*/
/*                              打印FOC状态                                    */
/* 功能：输出电机运行状态、控制参数、PID参数、故障信息等调试数据              */
/* 输入：无                                                                   */
/* 输出：通过串口打印调试信息                                                 */
/* 应用场景：调试阶段，实时监控电机状态，定位问题                             */
/*============================================================================*/
void foc_print_status(void)
{  
  lq_printf("\n========== FOC Status ==========");  
  if (g_need_print)
  {
    g_need_print = 0;
    lq_printf("\n [PWM] CNT=%d/%d (%.0f%%)", 
              g_pwm_cnt_debug, g_pwm_period_debug,
              (float)g_pwm_cnt_debug / g_pwm_period_debug * 100);
  }
  // 电压
  lq_printf("\n Vbus: %.2f V", foc.voltage.vbus);
  // 打印电流参数
  lq_printf("\n ADC raw: u=%d, w=%d,bat=%d", g_adc_a_result, g_adc_b_result,g_adc_c_result);
  lq_printf("\n ADC offset: %.1f, %.1f", foc.current.adc_offset[0], foc.current.adc_offset[1]);  
  lq_printf("\n Current: ia=%.2fA, ib=%.2fA, ic=%.2fA", foc.current.ia, foc.current.ib,foc.current.ic);
  lq_printf("\n Iq ref: %.2f A, Iq actual: %.2f A", foc.current.iq_ref, foc.current.iq);
  lq_printf("\n Id ref: %.2f A, Id actual: %.2f A", foc.current.id_ref, foc.current.id);   
  
  // 打印相电流：峰峰值 + 峰值 + 有效值（格式完全统一）
  lq_printf("\n Current: pp=%.2fA, peak=%.2fA, rms=%.2fA", foc.current.pp, foc.current.peak,foc.current.rms);
  
  // 运行模式
  const char* mode_str = "UNKNOWN";
  switch(foc.control.run_mode)
  {
    case FOC_MODE_STOP: mode_str = "STOP"; break;
    case FOC_MODE_POSITION_MODE: mode_str = "POS"; break;
    case FOC_MODE_SPEED_MODE: mode_str = "SPEED"; break;
    case FOC_MODE_CALIBRATION: mode_str = "CAL"; break;
    case FOC_MODE_TORQUE_MODE: mode_str = "TORQUE"; break;
  }
  lq_printf("\n Mode: %s | Control: %s | ID:0x%02X", mode_str, 
            control_mode == FOC_MODE_SPEED_MODE ? "SPEED" : 
            (control_mode == FOC_MODE_POSITION_MODE ? "POS" : 
             (control_mode == FOC_MODE_TORQUE_MODE ? "TORQUE" : "STOP")),THIS_MOTOR_ID);
  
  // 根据模式显示目标与实际值
  if (foc.control.run_mode == FOC_MODE_TORQUE_MODE)
  {
    // 扭矩模式显示
    lq_printf("\n Torque: target=%.2f N.m | actual=%.2f N.m", foc.control.target_torque, foc.control.actual_torque);
    lq_printf("\n Speed: %.1f rad/s | Iq=%.2f A", foc.angle.mech_speed, foc.current.iq);
  }
  else
  {
    // 速度/位置模式显示
    lq_printf("\n Target: %.1f rad/s | Actual: %.1f rad/s",foc.control.target_speed, foc.angle.mech_speed);
  }
  
  lq_printf("\n Position: cum=%.4frad, target=%.4f, mech=%.4f", foc.angle.cum_angle, foc.control.target_angle, foc.angle.mech_angle);
  lq_printf("\n SVPWM sector: %d", foc.voltage.svpwm_sector);
  // 校准结果
  lq_printf("\n Calib: %s, offset: %.2f rad", calibration_result == 0 ? "OK" : "!!!!FAIL!!!!", foc.motor.el_angle_offset);
  
  // 故障
  if (foc.control.fault_flag)
  {
    lq_printf("\n *** MOTOR %d FAULT: 0x%04X ",THIS_MOTOR_ID,foc.control.fault_code);
    
    // 详细错误类型判断
    if (foc.control.fault_code & 0x01) lq_printf("  - Over Current*** \r\n");
    if (foc.control.fault_code & 0x02) lq_printf("  - Over Voltage*** \r\n");
    if (foc.control.fault_code & 0x04) lq_printf("  - Under Voltage*** \r\n");
    if (foc.control.fault_code & 0x08) lq_printf("  - Over Temp*** \r\n");
    if (foc.control.fault_code & 0x10) lq_printf("  - Blocked*** \r\n");
    if (foc.control.fault_code & 0x20) lq_printf("  - Encoder Error*** \r\n");
  }    
  lq_printf("\n CAN RX: ID=0x%02X; angle=%.2f; speed= %d; heartbeat= %d; ",g_node0_rx_prt.id, g_node0_rx_prt.angle,g_node0_rx_prt.speed,g_node0_rx_prt.heartbeat);     
  lq_printf("\n CAN TX: ID=0x%02X; angle=%.2f; speed= %d; heartbeat= %d; ",g_node0_tx_status.id, g_node0_tx_status.angle,g_node0_tx_status.speed,g_node0_tx_status.heartbeat); 
  lq_printf("\n================================\n");
}

//