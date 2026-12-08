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

#define LIMIT(x, min, max)      ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))

#define ABS(x)                  ((x) < 0 ? -(x) : (x))
#define SIGN(x)                 ((x) >= 0 ? 1 : -1)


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
#define PROTECT_CHECK_FREQ        100.0f   // 保护检查频率(100Hz)
#define PROTECT_CHECK_CNT   (uint32_t)(FOC_MAIN_FREQ / PROTECT_CHECK_FREQ)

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
 * @brief ͨ�õ�������ṹ��
 * @note  ����������FOC��������������������ͱ������������
 */
typedef struct
{
    uint8_t pole_pairs;         // ��������������ת�Ӵż���������8�Լ���
    bool encoder_dir_reverse;   // ����������ת��true-������false-Ĭ�Ϸ���
    bool encoder_lose_flag;     // ��������ʧ��־��true-��ʧ��false-����
    float el_angle_offset;      // ��Ƕ����ƫ�ƣ�У׼��ĵ�Ƕ���㲹��ֵ (rad)
    float encoder_angle_offset; // ��е�Ƕ����ƫ�ƣ���������е��㲹��ֵ (rad)
    float el_offset_map[FOC_EL_OFFSET_MAP_LEN]; // 电角度温度补偿表,用于角度校准
    float calibration_current;  // У׼ʱע�������ֵ��ת��У׼�õ��� (A)
} foc_motor_param_t;


/**
 * @brief ��������������任�ṹ��
 * @note  ����ԭʼ��������ֵ��Clark/Park�任�����������PIDĿ��ֵ��
 */
typedef struct
{
    float ia;               // A�����������ԭʼֵ (A)
    float ib;               // B�����������ԭʼֵ (A)
    float ic;               // C�����������ֵ��ia+ib+ic=0��(A)
    float ialpha;           // ���������Clark�任�������� (A)
    float ibeta;            // ���������Clark�任�������� (A)
    float id;               // d�������Park�任��ֱ����� (A)
    float iq;               // q�������Park�任������� (A)
    float id_ref;           // d�����Ŀ��ֵ��������PID���� (A)
    float iq_ref;           // q�����Ŀ��ֵ��������PID���� (A)
    float current_filter_k; // ������ͨ�˲�ϵ����0~1��ԽС�˲�Խ����
    float adc_offset[2];    // ADC���ƫ�ƣ�2·��������ͨ������㲹��ֵ
    float adc_origin[2];    // ADCԭʼֵ��δУ׼��ADC����ԭʼ����
    float el_angle_sin;     // ��ǰ��Ƕ�����ֵ��Park�任��
    float el_angle_cos;     // ��ǰ��Ƕ�����ֵ��Park�任��
    
    float pp;        // ����� ���ֵ (A)  �� ��Ӧʾ����240mV~460mV
    float peak;      // ����� ��ֵ (A)
    float rms;       // ����� ��Чֵ (A)  �� ���
    // ========================================================

} foc_current_t;

/**
 * @brief ��ѹ������SVPWM���ƽṹ��
 * @note  ������ѹ����任�����SVPWM��ز�����ĸ�ߵ�ѹ����
 */
typedef struct
{
    float ua;            // A���ѹָ�SVPWM�����A��ռ�ձ�(0~1)
    float ub;            // B���ѹָ�SVPWM�����B��ռ�ձ�(0~1)
    float uc;            // C���ѹָ�SVPWM�����C��ռ�ձ�(0~1)
    float ualpha;        // �����ѹ����Park�任�������� (V)
    float ubeta;         // �����ѹ����Park�任�������� (V)
    float ud;            // d���ѹ��������PID���d���ѹ (V)
    float uq;            // q���ѹ��������PID���q���ѹ (V)
    float vbus;           // ĸ�ߵ�ѹʵʱֵ����Դ�����ѹ (V)
    float vbus_filter_k; // ĸ�ߵ�ѹ�˲�ϵ����0~1��ƽ��ĸ�ߵ�ѹ����
    uint8_t svpwm_sector; // ��ǰSVPWM������0~5����ʶ��ѹʸ����������
} foc_voltage_t;

/**
 * @brief �Ƕ����ٶȽ���ṹ��
 * @note  ����������ԭʼ���ݡ���е/��ǶȽ��㡢�ٶ��˲���
 */
typedef struct
{
    float raw_angle;           // ������ԭʼ�Ƕȣ�δУ׼��ԭʼֵ (rad)
    float cum_angle;           // �ۼ��ܻ�е�Ƕȣ�������Ȧ�ۼƵĻ�е�Ƕ� (rad)
    float mech_speed;         // ��е���ٶȣ�������еת�� (rad/s)
    float elec_speed;         // ����ٶȣ���Ƕ�ת�� (rad/s) = ��еת�� * ������
    float mech_angle;         // ��ǰ��е�Ƕȣ�У׼��ĵ�Ȧ��е�Ƕ� (rad)
    float el_angle;           // ��ǰ��Ƕȣ�����Park�任�ĵ�Ƕ� (rad)
    float speed_filter_k;     // �ٶȵ�ͨ�˲�ϵ����0~1��ƽ���ٶȲ���
    float ramped_target_speed;// б��Ŀ���ٶȣ����Ӽ������Ƶ�Ŀ���ٶ� (rad/s)
    float plus_accel_max;     // ���������ٶȣ��ٶ�б������ (rad/s2)
    float minus_accel_max;    // �������ٶȣ��ٶ�б������ (rad/s2)
    float origin_angle;       // ԭ��λ�ã�����ʱ��¼��
    float min_position;       // ��Сλ�ã����ԭ�㣩
    float max_position;       // ���λ�ã����ԭ�㣩
} foc_angle_t;

typedef struct {
  float target_torque;      // Ŀ��Ť�� N��m
  float torque_constant;    // Ť�س��� N��m/A
  float max_torque;         // ���Ť������
} foc_torquectrl_t;

typedef struct {
    float stiffness;        // ����ն� K (N��m/rad)
    float damping;          // �������� B (N��m��s/rad)
    float equilibrium;      // ƽ��λ�� ��0 (rad)
    float feedforward;      // ǰ��Ť��;
    float stiffness_min;    // ��С�ն�
    float stiffness_max;    // ���ն�
} foc_vmc_t;

// MIT�迹���Ʋ���
typedef struct {
    float target_pos;       // Ŀ��λ��
    float target_vel;       // Ŀ���ٶ�
    float target_torque;    // Ŀ��Ť��
    float kp;               // λ�øն�
    float kd;               // �ٶ�����
} foc_mit_t;

// У׼���Ʋ���
typedef struct {
    uint8_t calib_state;    // У׼״̬
    uint8_t calib_progress; // У׼����
} foc_calib_t;
/**
 * @brief ����Ŀ����״̬�ṹ��
 * @note  �����������Ŀ��ֵ������״̬��־��������־��
 */
typedef struct
{
    float target_angle;    // Ŀ��λ�ã�λ��ģʽ�µĽǶȸ��� (rad)
    float target_speed;    // Ŀ���ٶȣ��ٶ�ģʽ�µ�ת�ٸ��� (rad/s)
    float target_torque;   // Ŀ��Ť�أ�Ť��ģʽ�µ�Ť�ظ��� (N��m)
    float actual_torque;   // ʵ�����Ť�أ�����������ʵ��Ť�� (N��m)

    float speed_step;      // �ٶȵ�������������/�ֶ�����ʱ�ĵ��ε����� (rad/s)
    float speed_limit;     // �ٶ����޷����������ת�� (rad/s)
    float angle_limit;     // λ�����޷���Χ���Ƕ����������ڶ���Χ (rad)
    float current_limit;   // �����޷����������������� (A)

    bool direction_flag;     // ����ת��־��true-��ת��false-��ת
    bool moving_flag;        // ����ת����־��true-��������У�false-ֹͣ
    bool fault_flag;         // ���ϱ�־��true-���ϣ�false-����
    uint64_t fault_code;     // �����룺��ͬλ������ͬ�������ͣ��ο�FOC_FAULT_*�꣩
    foc_run_mode_e run_mode; // ��ǰ����ģʽ��ö������
    bool calibration_flag;   // У׼��־��true-У׼�У�false-δУ׼
    uint8_t manual_control;  // �ֶ����Ʊ�־
} foc_control_t;

/**
 * @brief ��������ṹ��
 * @note  �������ౣ����ֵ��ʵʱ���ֵ�����ڵ����ȫ����
 */
typedef struct
{
    /* ������ֵ */
    float over_current_th;  // ����������ֵ��������ֵ�������� (A)
    float over_voltage_th;  // ��ѹ������ֵ��ĸ�ߵ�ѹ���� (V)
    float under_voltage_th; // Ƿѹ������ֵ��ĸ�ߵ�ѹ���� (V)
    float over_temp_th;     // ���±�����ֵ���¶����� (��C)

    /* ʵʱ���ֵ */
    float phase_current_max; // ��ǰ������������������е����ֵ (A)
    float vbus_voltage;      // ��ǰĸ�ߵ�ѹ��ʵʱ������ĸ�ߵ�ѹ (V)��������������
    float vbus_current;
    float temperature;       // ��ǰ�¶ȣ����/�������¶� (��C)
    /* ��ѹʸ���޷� */
    float voltage_limit;     // SVPWM��ѹʸ������ֵ����ֹ������ (V)
    
} foc_protect_t;

/**
 * @brief ��ʱ��Ƶ�ʽṹ��
 * @note  �����������ڡ���·Ƶ�ʡ�ͨ�ų�ʱ��ʱ����ز���
 */
typedef struct
{
    volatile uint64_t timestamp; // ϵͳʱ������ۼ�����ʱ�� (us)
    volatile float time_s;       // ��ǰʱ�䣺�뼶ʱ�� (s)

    float ts;                 // ���������ڣ�FOC��ѭ��ִ������ (s)
    uint32_t freq;             // ������Ƶ�ʣ�1/ts (Hz)

    uint32_t angle_loop_freq; // λ�û�����Ƶ�ʣ�λ�û�ִ��Ƶ�� (Hz)
    uint32_t speed_loop_freq; // �ٶȻ�����Ƶ�ʣ��ٶȻ�ִ��Ƶ�� (Hz)
    uint32_t angle_loop_cnt;  // λ�û�������ֵ����ѭ�������ﵽ��ִֵ��λ�û�
    uint32_t speed_loop_cnt;  // �ٶȻ�������ֵ����ѭ�������ﵽ��ִֵ���ٶȻ�

    float speed_loop_ts;     // �ٶȻ����ڣ�1/speed_loop_freq (s)
    float angle_loop_ts;     // λ�û����ڣ�1/angle_loop_freq (s)

    volatile float comm_timeout_th;   // ͨ�ų�ʱ��ֵ����ͨ��ʱ�ı���ʱ�� (s)
    volatile float comm_timeout_time; // ͨ�ų�ʱ��ʱ�����ϴ�ͨ�ź���ۼ�ʱ�� (s)
    bool comm_timeout_enable_flag;     // ͨѶ��ʧ����ʹ�ܣ�true-ʹ�ܣ�false-����
} foc_timing_t;

/**
 * @brief �ٶȻ�PID�����ṹ��
 * @note  �ٶȱջ����Ƶ�PID����������ʱ����
 */
typedef struct
{
    float kp;        // ����ϵ����������Ӧ���
    float ki;        // ����ϵ����������̬���
    float kd;        // ΢��ϵ�������Ƴ���
    float ki_limit;  // �����޷�����ֹ���ֱ���
    float out_limit; // ����޷���PID������ֵ

    /* ����ʱ���� */
    float integral;  // �����ۻ�ֵ��ʵʱ���ֺ�
    float last_err;  // �ϴ���΢�ּ�����
} foc_pid_speed_t;

/**
 * @brief λ�û�PID�����ṹ��
 * @note  λ�ñջ����Ƶ�PID����������ʱ����
 */
typedef struct
{
    float kp;        // ����ϵ����������Ӧλ�����
    float ki;        // ����ϵ����������̬λ�����
    float kd;        // ΢��ϵ��������λ�ó���
    float ki_limit;  // �����޷�����ֹ���ֱ���
    float out_limit; // ����޷���PID�������ٶ�ֵ (rad/s)

    /* ����ʱ���� */
    float integral;  // �����ۻ�ֵ��ʵʱ���ֺ�
    float last_err;  // �ϴ���΢�ּ�����
} foc_pid_pos_t;

/**
 * @brief ������PID�����ṹ��
 * @note  �����ջ����Ƶ�PID������d/q�������
 */
typedef struct
{
    float kp;        // ����ϵ��
    float ki;        // ����ϵ��
    float kd;        // ΢��ϵ��
    float ki_limit;  // �����޷�
    float out_limit; // ����޷�

    /* ����ʱ���� */
    float id_integral; // d������ۻ�ֵ
    float iq_integral; // q������ۻ�ֵ
    float id_last_err; // d���ϴ����
    float iq_last_err; // q���ϴ����
} foc_pid_current_t;

/**
 * @brief FOC�����ƽṹ��
 * @note  ���������ӽṹ�壬�γ�������FOC���Ʋ�����
 */
typedef struct
{
    foc_joint_param_t   joint;        // �ؽڵ������
    foc_motor_param_t   motor;        // ͨ�õ������
    foc_current_t       current;      // ����������任
    foc_voltage_t       voltage;      // ��ѹ��SVPWM
    foc_angle_t         angle;        // �Ƕ����ٶȽ���
    foc_control_t       control;      // ����Ŀ����״̬
    foc_protect_t       protect;      // ��������
    foc_timing_t        timing;       // ��ʱ��Ƶ��
    foc_pid_speed_t     pid_speed;    // �ٶȻ�PID
    foc_pid_pos_t       pid_pos;      // λ�û�PID
    foc_pid_current_t   pid_current;  // ������PID
    foc_torquectrl_t    torque;
    foc_vmc_t           vmc;
    foc_mit_t           mit;
    foc_calib_t        calibration;
} foc_t;

/**
 * @brief EEPROM�־û����ݽṹ��
 * @note  �洢��Ҫ���籣��Ĳ������ϵ���EEPROM��ȡ
 * @attention �ṹ���С��Ϊ4�ֽڱ�����ȷ��EEPROM��д����
 */
typedef struct
{
    float adc_offset[2];        // ����ADC���ƫ�ƣ�У׼�󱣴�
    float el_angle_offset;      // ��Ƕ����ƫ�ƣ�У׼�󱣴�
    float mech_angle_offset;    // ��е�Ƕ����ƫ�ƣ�У׼�󱣴�
    float default_target_angle; // �ϵ�Ĭ��Ŀ��Ƕȣ�����������ʼλ�� (rad)
    int joint_id;               // �ؽ�ID����ʶ��ͬ�ؽ�
    int reserved;               // �ֽڶ��뱣����ȷ���ṹ���СΪ4�ֽڱ���
} foc_ee_data_t;

/* ==================== ȫ�ֱ�������  ����У׼���ݵ�Flash  =================== */
extern foc_t foc;              // ȫ��FOC���ƽṹ�壬�������ļ�����
extern foc_ee_data_t ee_data;           // EEPROM�־û����ݣ��洢У׼������ADCƫ�Ƶȣ�

extern uint8_t calibration_result;  // У׼��� 0-�ɹ� 1-ʧ��
/*============================================================================*/
/*                              ��������                                       */
/*============================================================================*/
void foc_init(void);
void foc_update(void);
uint8_t foc_set_run_mode(foc_run_mode_e mode);
void foc_set_target_angle(float angle);
void foc_set_target_position_relative(float relative_angle, float speed);
void foc_set_target_position_inc(float angle, float speed);
void foc_set_target_position_abs(float angle, float speed);
void foc_set_target_speed(float speed);
void foc_set_pos_pid(float kp, float ki, float kd, float out_limit);
void foc_set_speed_pid(float kp, float ki, float kd, float out_limit);
void foc_set_current_pid(float kp, float ki, float kd, float out_limit);

void speed_update(void);
void current_loop(void);
void speed_loop(void);
void position_loop(void);
void current_sample(void);
void protect_check(void);

void key_scan(void);
void foc_print_status(void);
void foc_measure_adc_offset(void);
uint8_t foc_calibration_task(void);
uint8_t foc_calibration_task_fixed(void);


#endif /* _FOC_CONTROL_H_ */