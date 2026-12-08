/******************************************************************************
* @file    lq_canfd.h
* @brief   CAN FD 驱动 & FOC 电机控制 头文件
* @author  龙邱智能 chiusir
* @version 4.1
* @date    2026.04.24
* @IDE     IAR9.40.1
******************************************************************************
*/

#ifndef __BALANCE_CONTROL_H__
#define __BALANCE_CONTROL_H__

#include <stdint.h>
#include <stdbool.h>

/*----------------------------------------------------------------------------*/
// 双环PID参数 (PI外环 + P内环)
/*----------------------------------------------------------------------------*/


#define ANGLE_I_MAX                20.0f     // 积分上限
#define ANGLE_I_LEAK               0.999f   // 积分泄漏

#define GYRO_SCALE                 0.03052f // Gyro归一化 (1000dps/32768)
#define MOTOR_DEADZONE             3        // 电机死区
#define OUTPUT_LIMIT               35.0f    // 输出限幅
#define ANGLE_DEADZONE             0.05f    // 角度死区

/* ★ 运动控制参数 ★ */
#define TURN_SPEED_DEFAULT         8        // 转向差速步进
#define TURN_SPEED_MAX             30       // 转向最大值
#define FORWARD_SPEED_DEFAULT      10       // 默认前进速度

#define PITCH_OFFSET_STEP          0.2f     // 前进/后退每次角度变化(°)
#define PITCH_OFFSET_MAX           30.0f     // 最大倾斜角度(°)

#define WHEEL_SPEED_MAX            200      // 轮子最大速度

/*----------------------------------------------------------------------------*/
// CAN通信超时
/*----------------------------------------------------------------------------*/
#define CAN_TIMEOUT_MAX            250       // 50ms无响应触发停机

/*----------------------------------------------------------------------------*/
// 关节参数
/*----------------------------------------------------------------------------*/
#define JOINT_ANGLE_MIN            -14.0f
#define JOINT_ANGLE_MAX            +14.0f
#define JOINT_ANGLE_HOME            0.0f
#define JOINT_ANGLE_STAND          +5.0f
#define JOINT_ANGLE_SQUAT          -10.0f

#define JOINT_SPEED_DEFAULT        100
#define JOINT_SPEED_JUMP           200

/*----------------------------------------------------------------------------*/
// 系统与安全
/*----------------------------------------------------------------------------*/
#define TASK_UART_PERIOD           20
#define TASK_LED_PERIOD            500
#define TASK_STATUS_PERIOD         1000

#define ANGLE_SAFE_MAX            45.0f
#define ANGLE_DANGER_MAX          60.0f

#define LIMIT(x, min, max)      ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))


/*----------------------------------------------------------------------------*/
// 数据结构
/*----------------------------------------------------------------------------*/
typedef struct {
  float accel_x, accel_y, accel_z;
  float gyro_x, gyro_y, gyro_z;
  float temperature;
} imu_data_t;

typedef struct {
  float pitch, roll, yaw;
  float pitch_rate, roll_rate, yaw_rate;
} attitude_t;

typedef enum {
  ROBOT_STANDBY = 0,
  ROBOT_STAND,
  ROBOT_HIGHEST,
  ROBOT_BALANCE,
  ROBOT_SQUAT,
  ROBOT_TURN_LEFT,
  ROBOT_TURN_RIGHT,
  ROBOT_ESTOP,
} robot_state_t;

typedef struct {
  int16_t left_walk_speed;
  int16_t right_walk_speed;
  float   balance_output;
  float   user_input;
  float   joint_position[4];
  int16_t joint_speed;
} balance_output_t;


/**
 * @brief LQR平衡控制器
 * 
 * 状态: x = [pitch, gyro, wheel_pos, wheel_speed]
 * 输出: u = -Kx (电机指令)
 * 
 * LQR增益K通过MATLAB/Python离线计算, 固定在代码中
 */
typedef struct {
    float pitch;         // 倾角 (°)
    float pitch_rate;    // 倾角速度 (°/s)  
    float wheel_pos;     // 轮子累积位置
    float wheel_speed;   // 轮子速度
} LQR_State_t;

/*----------------------------------------------------------------------------*/
// 外部变量
/*----------------------------------------------------------------------------*/
extern float  g_angle_kp;                   // 外环Kp
extern float  g_angle_ki;                   // 外环Ki (新增)
extern float  g_angle_kd;                   // 内环Kd

extern int16_t s_turn_speed;                // ★ 转向速度 (负=左, 正=右, 0=不转)
extern int16_t s_forward_speed;             // ★ 前进速度 (正=前, 负=后, 0=不动)

extern volatile uint16_t s_can_timeout_cnt; // CAN超时计数
extern float g_pitch_offset;                // 角度零点偏移
extern float  s_dbg_pitch;                  // 调试: 角度
extern float  s_dbg_gyro;                   // 调试: 角速度
extern volatile uint8_t s_dbg_flag;         // 调试: 打印标志
extern Euler_angles_t target_angle;         // 目标姿态角

extern balance_output_t  g_balance_output;
extern volatile uint32_t g_system_tick_ms;
extern robot_state_t g_robot_state;
extern volatile uint8_t s_foc_fb_speed_valid;
extern uint8_t watchdog_tripped;
extern volatile uint8_t s_warn_flag;
extern volatile uint8_t s_estop_flag;
extern uint8_t s_first_run ;
extern volatile uint8_t g_motion_cmd;
/*----------------------------------------------------------------------------*/
// 函数声明
/*----------------------------------------------------------------------------*/
int   imu_init(void);
int   imu_read_raw(imu_data_t *data);
void  imu_get_attitude(attitude_t *attitude);
float imu_get_pitch(void);
float imu_get_pitch_rate(void);
bool  imu_self_test(void);
void  imu_calibrate(uint16_t samples);

/* ════════════════════════════ PI+P接口 ════════════════════════════ */
void Balance_Controller_Init(void);
void Balance_Controller_Update(void);
void Balance_Set_Target(float pitch, float roll, float yaw);
void Balance_Set_State(robot_state_t state);
void Balance_Set_Kp(float kp);
void Balance_Set_Ki(float ki);
void Balance_Set_Kd(float kd);
float Balance_Get_Kp(void);
float Balance_Get_Ki(void);
float Balance_Get_Kd(void);
void  Balance_Set_Pitch_Offset(float offset);
float Balance_Get_Pitch_Offset(void);

void  Joint_Controller_Update(void);
void  print_status(void);
void  Balance_Calibrate_Pitch(void);
void  Balance_Set_Target_Pitch(float deg);
void  Balance_Update_FOC_Feedback(uint8_t motor_id, int16_t actual_rpm);
void  Balance_Clear_FOC_Feedback(void);
void  Balance_Check_CAN_Watchdog(uint32_t now);

void  UART_Command_Init(void);
void  UART_Command_Process(void);

/* 函数声明 */
const char* RobotState(robot_state_t state); // ★ 新增: 状态转字符串

#endif