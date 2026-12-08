/**
 * @file foc_motor_motion.h
 * @brief 4关节FOC电机姿态控制（串口命令驱动）
 * 
 * 角度协议:
 *   - 内部单位: rad (浮点数)
 *   - 发送单位: rad × 100 (int16)
 *   - 语义: 相对原点的累加角度 (接收端: new_abs = current_abs + angle)
 * 
 * ★ 所有电机原点(0 rad) = 最低位 ★
 * 
 *   ┌────────────────────────────────────────────────────┐
 *   │  ID    │ 名称  │ 方向 │ 0rad含义 │ 最高位值        │
 *   ├────────┼───────┼──────┼──────────┼─────────────────┤
 *   │ 0x51   │ 左前  │ 正向 │ 最低位   │ +14 (最高)      │
 *   │ 0x52   │ 左后  │ 反向 │ 最低位   │ -14 (最高)      │
 *   │ 0x53   │ 右前  │ 反向 │ 最低位   │ -14 (最高)      │
 *   │ 0x54   │ 右后  │ 正向 │ 最低位   │ +14 (最高)      │
 *   └────────────────────────────────────────────────────┘
 */

#ifndef __FOC_MOTOR_MOTION_H__
#define __FOC_MOTOR_MOTION_H__

#include "include.h"

/* ======================== 电机ID ======================== */
#define LEFT_FRONT_MOTOR_ID      0x51u
#define LEFT_BACK_MOTOR_ID       0x52u
#define RIGHT_FRONT_MOTOR_ID     0x53u
#define RIGHT_BACK_MOTOR_ID      0x54u

#define IDX_LF   0
#define IDX_LB   1
#define IDX_RF   2
#define IDX_RB   3

/* ======================== 运动参数 ======================== */
#define DEFAULT_SPEED       20          /* rad/s */

/* ======================== 限位 (rad) ======================== */
#define ANGLE_MAX_LF        (+14.0f)
#define ANGLE_MIN_LF        (0.0f)
#define ANGLE_MAX_LB        (0.0f)
#define ANGLE_MIN_LB        (-14.0f)
#define ANGLE_MAX_RF        (0.0f)
#define ANGLE_MIN_RF        (-14.0f)
#define ANGLE_MAX_RB        (+14.0f)
#define ANGLE_MIN_RB        (0.0f)

/* ======================== 步进增量 ======================== */
#define STEP_DELTA_RAD      (0.5f)

/* ======================== 公共接口 ======================== */

void Motion_Init(void);

/** 设置4个关节绝对角度并发送 */
void Motion_Set4Joints(float lf, float lb, float rf, float rb, int16_t speed);

/** 单个电机步进 (内部维护当前位置, 自动限位) */
void Motion_StepJoint(uint8_t idx, float delta_rad);

/** 立即发送当前缓冲区 */
void Motion_SendNow(void);

/** 急停 */
void Motion_EStop(void);

/* 预设姿态 */
void Motion_Highest(void);
void Motion_Lowest(void);
void Motion_Stand(void);
void Motion_Squat(void);

/* 单腿步进 */
void Motion_LeftFrontUp(void);
void Motion_LeftFrontDown(void);
void Motion_LeftBackUp(void);
void Motion_LeftBackDown(void);
void Motion_RightFrontUp(void);
void Motion_RightFrontDown(void);
void Motion_RightBackUp(void);
void Motion_RightBackDown(void);

/* 全部步进 */
void Motion_AllStepUp(void);
void Motion_AllStepDown(void);

/* 横向倾斜补偿 */
void Motion_Roll_Compensation(float roll_deg, float max_comp);

/* 弹跳 (空函数，后续自行实现) */
void Motion_Bounce_Start(void);
void Motion_Bounce_Stop(void);
void Motion_Bounce_Update(void);
uint8_t Motion_Bounce_IsActive(void);
void Motion_Bounce_InPlace(void);
void Motion_Bounce_Stair(void);

#endif