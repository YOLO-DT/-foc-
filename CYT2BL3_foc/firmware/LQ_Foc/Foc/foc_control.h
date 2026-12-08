/*
******************************************************************************
* @file           : foc_control.h
* @brief          : FOC控制算法核心，支持多种控制模式的头文件
* @author         : 长秋科技 chiusir
* @version 4.2
* @date    2026.04.3
******************************************************************************
* @attention
*
* 本文件包含FOC控制算法的核心数据结构和对外接口，三环控制原理
* 1. 模块化设计，易于维护和扩展
* 2. 支持扩展至MIT模式和弹跳控制模式
* 3. 代码规范：添加注释，统一编码规范
* 4. 可靠性：支持热更新和故障处理
*
* 针对机器人关节的高性能无刷直流电机FOC闭环控制
* 支持编译环境：Keil MDK / GCC / Clang
*
******************************************************************************
*/

#ifndef _FOC_CONTROL_H_  // 防止头文件重复包含
#define _FOC_CONTROL_H_

/* ==================== 公共头文件 ==================== */
#include "allheader.h"

/*============================================================================*/
/*                              宏定义                                         */
/*============================================================================*/

#define LIMIT(x, min, max)      ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))//限制值在[min,max]范围内

#define ABS(x)                  ((x) < 0 ? -(x) : (x))//取绝对值
#define SIGN(x)                 ((x) >= 0 ? 1 : -1)//取符号，正数返回1，负数返回-1


//ADC_TO_CURRENT = V_ref / (ADC_max * R_sense * Gain)
//= 3.3 / (4095 * 0.005 * 20)
//= 3.3 / 409.5
//= 0.00806 A/LSB 
// ADC转换系数: 10毫欧对应0.00403f 
// ADC转换系数: 5毫欧对应0.00806f 
// ADC转换系数: 1毫欧对应0.0403f 
#define ADC_TO_CURRENT         0.00806f   // ADC值到电流(A)的转换系数(5毫欧电阻正确值)

#define ADC_OFFSET_DEFAULT      2048.0f   // ADC默认零点偏移

#define VBUS_DIVIDER_RATIO        11.0f   // 母线电压分压比

//#define ADC_TO_VOLTAGE      (3.27f / 4095.0f * VBUS_DIVIDER_RATIO)  // ADC电压转换系数0.0088f 
#define ADC_TO_VOLTAGE          0.0088f   // 电压实际值转换

// 速度相关阈值
#define LOW_SPEED_THRESHOLD        5.0f   // 低速阈值(rad/s)
#define ZERO_SPEED_THRESHOLD       0.2f   // 零速判断阈值
#define STATIC_DEAD_ZONE           0.1f   // 静态死区(rad)

// 保护阈值(用于硬件保护)
#define OVER_CURRENT_TH           35.0f   // 过流保护阈值(A)
#define OVER_VOLTAGE_TH           20.0f   // 过压保护阈值(V)
#define UNDER_VOLTAGE_TH           7.5f   // 欠压保护阈值(V)
#define OVER_TEMP_TH              85.0f   // 过热保护阈值(度C)
#define POSITION_LIMIT        PI2*10.0f   //位置限制10圈 */

// 控制频率
#define FOC_MAIN_FREQ          20000.0f   // FOC主循环频率(20kHz)
#define FOC_SPEED_LOOP_FREQ     1000.0f   // 速度环频率(1kHz)
#define FOC_ANGLE_LOOP_FREQ      500.0f   // 位置环频率(500Hz)
#define PROTECT_CHECK_FREQ        100.0f  // 保护检查频率(100Hz)
#define PROTECT_CHECK_CNT   (uint32_t)(FOC_MAIN_FREQ / PROTECT_CHECK_FREQ)// 保护检查计数器

#define FOC_UNDER_VOLTAGE_TH       8.0f   // 欠压保护阈值(V)
#define FOC_OVER_VOLTAGE_TH       28.0f   // 过压保护阈值(V)
#define FOC_OVER_CURRENT_TH       35.0f   // 过流保护阈值(A)
#define FOC_OVER_TEMP_TH          85.0f   // 过热保护阈值(度C)

#define FOC_EL_OFFSET_MAP_LEN       32    // 电角度偏移映射表长度
#define FOC_COMM_TIMEOUT_TH        5.0f   // 通信超时阈值(s)

/**
 * @brief 故障代码定义(对应fault_code的位定义)
 */
#define FOC_FAULT_OVER_CURRENT  (1ULL << 0) // 0位:过流故障
#define FOC_FAULT_OVER_VOLTAGE  (1ULL << 1) // 1位:过压故障
#define FOC_FAULT_UNDER_VOLTAGE (1ULL << 2) // 2位:欠压故障
#define FOC_FAULT_ENCODER_LOST  (1ULL << 3) // 3位:编码器丢失
#define FOC_FAULT_COMM_TIMEOUT  (1ULL << 4) // 4位:通信超时
#define FOC_FAULT_OVER_TEMP     (1ULL << 5) // 5位:过热故障
#define FOC_FAULT_CALIBRATION   (1ULL << 6) // 6位:校准失败

/*============================================================================*/
/*                              结构定义                                     */
/*============================================================================*/
/**
 * @brief 电机位置数据(存储用)
 */
typedef struct
{
    float motor_angle;        // 电机角度(弧度)
    float cum_angle;          // 累计角度
    uint32_t checksum;        // 校验和
} motor_position_data_t;

/**
 * @brief 关节专用参数结构
 * @note  用于机器人/关节应用的减速比、输出方向等关节相关参数
 */
typedef struct
{
    int motor_id;               // 电机ID,用于系统中区分不同电机
    float reduction_ratio;      // 减速比,电机到输出轴的减速比例
    bool joint_output_reversal; // 关节输出反向,true-反向,false-正向
    float joint_speed;          // 关节实际速度,输出轴实际转速 (rad/s)
    float joint_angle;          // 关节实际角度,输出轴实际角度 (rad)
} foc_joint_param_t;

/**
 * @brief 通用电机参数结构体
 * @note  包含电机参数、FOC控制所需的基本参数和校准参数等
 */
typedef struct
{
    uint8_t pole_pairs;         // 电机极对数，转子磁极对数，如8对极
    bool encoder_dir_reverse;   // 编码器方向反转，true-反向，false-默认方向
    bool encoder_lose_flag;     // 编码器丢失标志，true-丢失，false-正常
    float el_angle_offset;      // 电角度偏移，校准后的电角度零点补偿值 (rad)
    float encoder_angle_offset; // 机械角度偏移，编码器机械零点补偿值 (rad)
    float el_offset_map[FOC_EL_OFFSET_MAP_LEN]; // 电角度温度补偿表,用于角度校准
    float calibration_current;  // 校准时的注入电流值，用于转子校准的电流 (A)
} foc_motor_param_t;


/**
 * @brief 电流采样与变换结构体
 * @note  包含原始电流采样值、Clark/Park变换结果、电流PID目标值等
 */
typedef struct
{
    float ia;               // A相电流采样原始值 (A)
    float ib;               // B相电流采样原始值 (A)
    float ic;               // C相电流计算值（ia+ib+ic=0）(A)
    float ialpha;           // 电流经过Clark变换后的α轴分量 (A)
    float ibeta;            // 电流经过Clark变换后的β轴分量 (A)
    float id;               // d轴电流经过Park变换后的直轴电流 (A)
    float iq;               // q轴电流经过Park变换后的交轴电流 (A)
    float id_ref;           // d轴电流目标值，用于电流PID控制 (A)
    float iq_ref;           // q轴电流目标值，用于电流PID控制 (A)
    float current_filter_k; // 电流低通滤波系数（0~1，越小滤波越强）
    float adc_offset[2];    // ADC零点偏移，2路电流采样通道的零点补偿值
    float adc_origin[2];    // ADC原始值，未校准的ADC采样原始数据
    float el_angle_sin;     // 当前电角度正弦值（Park变换用）
    float el_angle_cos;     // 当前电角度余弦值（Park变换用）
    
    float pp;        // 电流峰峰值 (A)  （对应示波器240mV~460mV）
    float peak;      // 电流峰值 (A)
    float rms;       // 电流有效值 (A)  最常用
    // ========================================================

} foc_current_t;

/**
 * @brief 电压采样与SVPWM控制结构体
 * @note  包含电压采样变换结果、SVPWM相关参数、母线电压采样
 */
typedef struct
{
    float ua;            // A相电压指令：SVPWM计算的A相占空比(0~1)
    float ub;            // B相电压指令：SVPWM计算的B相占空比(0~1)
    float uc;            // C相电压指令：SVPWM计算的C相占空比(0~1)
    float ualpha;        // α轴电压经过Park反变换后的分量 (V)
    float ubeta;         // β轴电压经过Park反变换后的分量 (V)
    float ud;            // d轴电压，电流环PID输出d轴电压 (V)
    float uq;            // q轴电压，电流环PID输出q轴电压 (V)
    float vbus;          // 母线电压实时值，电源输入电压 (V)
    float vbus_filter_k; // 母线电压滤波系数（0~1，平滑母线电压采样）
    uint8_t svpwm_sector;// 当前SVPWM扇区（0~5，标识电压矢量所在扇区）
} foc_voltage_t;

/**
 * @brief 角度与速度解析结构体
 * @note  包含编码器原始数据、机械/电角度解析、速度滤波等
 */
typedef struct
{
    float raw_angle;          // 编码器原始角度（未校准的原始值）(rad)
    float cum_angle;          // 累计总机械角度（多圈累计的机械角度）(rad)
    float mech_speed;         // 机械角速度（输出轴机械转速）(rad/s)
    float elec_speed;         // 电角速度（电角度转速）(rad/s) = 机械转速 * 极对数
    float mech_angle;         // 当前机械角度（校准后的单圈机械角度）(rad)
    float el_angle;           // 当前电角度（用于Park变换的电角度）(rad)
    float speed_filter_k;     // 速度低通滤波系数（0~1，平滑速度采样）
    float ramped_target_speed;// 斜坡目标速度（经过加减速限制的目标速度）(rad/s)
    float plus_accel_max;     // 正向最大加速度（速度斜坡限制）(rad/s2)
    float minus_accel_max;    // 负向最大加速度（速度斜坡限制）(rad/s2)
    float origin_angle;       // 原点位置（初始化时记录）
    float min_position;       // 最小位置（相对原点）
    float max_position;       // 最大位置（相对原点）
} foc_angle_t;

typedef struct {
  float target_torque;      // 目标扭矩 N·m
  float torque_constant;    // 扭矩常数 N·m/A
  float max_torque;         // 最大扭矩限制
} foc_torquectrl_t;

typedef struct {
    float stiffness;        // 虚拟刚度 K (N·m/rad)
    float damping;          // 虚拟阻尼 B (N·m·s/rad)
    float equilibrium;      // 平衡位置 θ0 (rad)
    float feedforward;      // 前馈扭矩;
    float stiffness_min;    // 最小刚度
    float stiffness_max;    // 最大刚度
} foc_vmc_t;

// MIT阻抗控制参数
typedef struct {
    float target_pos;       // 目标位置
    float target_vel;       // 目标速度
    float target_torque;    // 目标扭矩
    float kp;               // 位置刚度
    float kd;               // 速度阻尼
} foc_mit_t;

// 校准控制参数
typedef struct {
    uint8_t calib_state;    // 校准状态
    uint8_t calib_progress; // 校准进度
} foc_calib_t;
/**
 * @brief 控制目标与状态结构体
 * @note  包含控制目标值、运行状态标志、故障标志等
 */
typedef struct
{
    float target_angle;    // 目标位置（位置模式下的角度给定）(rad)
    float target_speed;    // 目标速度（速度模式下的转速给定）(rad/s)
    float target_torque;   // 目标扭矩（扭矩模式下的扭矩给定）(N·m)
    float actual_torque;   // 实际输出扭矩（电流环计算的实际扭矩）(N·m)

    float speed_step;      // 速度步进量（点动/手动控制时的单步增量）(rad/s)
    float speed_limit;     // 速度限制（最大允许转速）(rad/s)
    float angle_limit;     // 位置限制范围（角度限制，用于限制在定义范围）(rad)
    float current_limit;   // 电流限制（最大允许电流）(A)

    bool direction_flag;     // 方向标志，true-正转，false-反转
    bool moving_flag;        // 运行标志，true-正在运行中，false-停止
    bool fault_flag;         // 故障标志，true-故障，false-正常
    uint64_t fault_code;     // 故障码（不同位代表不同故障类型，参考FOC_FAULT_*宏）
    foc_run_mode_e run_mode; // 当前运行模式（枚举定义）
    bool calibration_flag;   // 校准标志，true-校准中，false-未校准
    uint8_t manual_control;  // 手动控制标志
} foc_control_t;

/**
 * @brief 保护参数结构体
 * @note  包含各类保护阈值、实时监测值，用于电机安全保护
 */
typedef struct
{
    /* 保护阈值 */
    float over_current_th;  // 过流保护阈值（电流最大值限制）(A)
    float over_voltage_th;  // 过压保护阈值（母线电压限制）(V)
    float under_voltage_th; // 欠压保护阈值（母线电压限制）(V)
    float over_temp_th;     // 过温保护阈值（温度限制）(°C)

    /* 实时监测值 */
    float phase_current_max; // 当前相电流最大值（采样电流最大值）(A)
    float vbus_voltage;      // 当前母线电压（实时采样母线电压）(V)（用于保护）
    float vbus_current;
    float temperature;       // 当前温度（电机/驱动器温度）(°C)
    /* 电压矢量限幅 */
    float voltage_limit;     // SVPWM电压矢量限制值（防止过调制）(V)
    
} foc_protect_t;

/**
 * @brief 定时器与频率结构体
 * @note  包含控制周期、回路频率、通信超时等时间相关参数
 */
typedef struct
{
    volatile uint64_t timestamp; // 系统时间戳（累加微秒时间）(us)
    volatile float time_s;       // 当前时间（秒级时间）(s)

    float ts;                  // 控制周期（FOC主循环执行周期）(s)
    uint32_t freq;             // 控制频率（1/ts）(Hz)

    uint32_t angle_loop_freq; // 位置环控制频率（位置环执行频率）(Hz)
    uint32_t speed_loop_freq; // 速度环控制频率（速度环执行频率）(Hz)
    uint32_t angle_loop_cnt;  // 位置环分频计数（主循环计数达到该值执行位置环）
    uint32_t speed_loop_cnt;  // 速度环分频计数（主循环计数达到该值执行速度环）

    float speed_loop_ts;     // 速度环周期（1/speed_loop_freq）(s)
    float angle_loop_ts;     // 位置环周期（1/angle_loop_freq）(s)

    volatile float comm_timeout_th;   // 通信超时阈值（无通信时的保护时间）(s)
    volatile float comm_timeout_time; // 通信超时计时（上次通信后累计时间）(s)
    bool comm_timeout_enable_flag;    // 通讯丢失保护使能（true-使能，false-禁用）
} foc_timing_t;

/**
 * @brief 速度环PID参数结构体
 * @note  速度闭环控制的PID参数及运行时变量
 */
typedef struct
{
    float kp;        // 比例系数（提高响应速度）
    float ki;        // 积分系数（消除稳态误差）
    float kd;        // 微分系数（抑制超调）
    float ki_limit;  // 积分限幅（防止积分饱和）
    float out_limit; // 输出限幅（PID输出最大值）

    /* 运行时变量 */
    float integral;  // 积分累计值（实时积分和）
    float last_err;  // 上次误差（微分计算用）
} foc_pid_speed_t;

/**
 * @brief 位置环PID参数结构体
 * @note  位置闭环控制的PID参数及运行时变量
 */
typedef struct
{
    float kp;        // 比例系数（提高响应位置误差）
    float ki;        // 积分系数（消除稳态位置误差）
    float kd;        // 微分系数（抑制位置超调）
    float ki_limit;  // 积分限幅（防止积分饱和）
    float out_limit; // 输出限幅（PID输出速度值 (rad/s)）

    /* 运行时变量 */
    float integral;  // 积分累计值（实时积分和）
    float last_err;  // 上次误差（微分计算用）
} foc_pid_pos_t;

/**
 * @brief 电流环PID参数结构体
 * @note  电流闭环控制的PID参数，d/q轴共用参数
 */
typedef struct
{
    float kp;        // 比例系数
    float ki;        // 积分系数
    float kd;        // 微分系数
    float ki_limit;  // 积分限幅
    float out_limit; // 输出限幅

    /* 运行时变量 */
    float id_integral; // d轴积分累计值
    float iq_integral; // q轴积分累计值
    float id_last_err; // d轴上次误差
    float iq_last_err; // q轴上次误差
} foc_pid_current_t;

/**
 * @brief FOC控制总结构体
 * @note  包含所有子结构体，形成完整的FOC控制参数
 */
typedef struct
{
    foc_joint_param_t   joint;        // 关节电机参数
    foc_motor_param_t   motor;        // 通用电机参数
    foc_current_t       current;      // 电流采样与变换
    foc_voltage_t       voltage;      // 电压与SVPWM
    foc_angle_t         angle;        // 角度与速度解析
    foc_control_t       control;      // 控制目标与状态
    foc_protect_t       protect;      // 保护参数
    foc_timing_t        timing;       // 定时器与频率
    foc_pid_speed_t     pid_speed;    // 速度环PID
    foc_pid_pos_t       pid_pos;      // 位置环PID
    foc_pid_current_t   pid_current;  // 电流环PID
    foc_torquectrl_t    torque;
    foc_vmc_t           vmc;
    foc_mit_t           mit;
    foc_calib_t        calibration;
} foc_t;

/**
 * @brief EEPROM持久化数据结构体
 * @note  存储需要掉电保存的参数，上电从EEPROM读取
 * @attention 结构体大小应为4字节倍数，确保EEPROM读写对齐
 */
typedef struct
{
    float adc_offset[2];        // 电流ADC零点偏移（校准后保存）
    float el_angle_offset;      // 电角度偏移（校准后保存）
    float mech_angle_offset;    // 机械角度偏移（校准后保存）
    float default_target_angle; // 上电默认目标角度（电机启动初始位置）(rad)
    int joint_id;               // 关节ID（标识不同关节）
    int reserved;               // 字节对齐保留（确保结构体大小为4字节倍数）
} foc_ee_data_t;

/* ==================== 全局变量声明  包含校准数据的Flash  =================== */
extern foc_t foc;              // 全局FOC控制结构体，供其他文件调用
extern foc_ee_data_t ee_data;           // EEPROM持久化数据，存储校准参数和ADC偏移等

extern uint8_t calibration_result;  // 校准结果 0-成功 1-失败
/*============================================================================*/
/*                              函数声明                                       */
/*============================================================================*/
void foc_init(void);
void foc_update(void);
uint8_t foc_set_run_mode(foc_run_mode_e mode);
void foc_set_target_speed(float speed);
void foc_set_speed_pid(float kp, float ki, float kd, float out_limit);
void foc_set_current_pid(float kp, float ki, float kd, float out_limit);

void speed_update(void);
void current_loop(void);
void speed_loop(void);

void current_sample(void);
void protect_check(void);

void key_scan(void);
void foc_print_status(void);
void foc_measure_adc_offset(void);
uint8_t foc_calibration_task(void);
uint8_t foc_calibration_task_fixed(void);


#endif /* _FOC_CONTROL_H_ */