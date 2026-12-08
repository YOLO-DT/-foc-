/**
 *****************************************************************************
 * @file    foc_homing.h
 * @brief   FOC 回零/归位功能
 *****************************************************************************
 */

#ifndef __LQ_HOMING_H__
#define __LQ_HOMING_H__

#include "allheader.h"
#include "foc_can.h"

// 回零参数
#define HOMING_SPEED        5.0f
#define HOMING_ACCEL        30.0f
#define HOMING_TOLERANCE    0.05f
#define HOMING_TIMEOUT      10.0f

// 电机配置结构体
typedef struct {
  uint8_t motor_id;
  foc_run_mode_e mode;
  float min_angle;
  float max_angle;
  const char* name;
} motor_config_t;

// 回零状态枚举
typedef enum {
  HOMING_STATE_IDLE = 0,
  HOMING_STATE_MOVING = 1,
  HOMING_STATE_ARRIVED = 2,
  HOMING_STATE_ERROR = 3
} HomingState_t;

// 电机归位结构体
typedef struct {
  uint8_t motor_id;
  float balance_position;
  float reduction_ratio;
  HomingState_t state;
  uint32_t timer;
  float current_output_angle;
  float target_motor_angle;
  char name[20];
} MotorHoming_t;

// 电机配置(6个电机)
static const motor_config_t motor_configs[] = {
  {LEFT_FRONT_MOTOR,  FOC_MODE_POSITION_MODE,   0.0f,  14.0f, "LEFT_FRONT"},
  {LEFT_BACK_MOTOR,   FOC_MODE_POSITION_MODE, -14.0f,   0.0f, "LEFT_BACK"},  
  {RIGHT_FRONT_MOTOR, FOC_MODE_POSITION_MODE, -14.0f,   0.0f, "RIGHT_FRONT"},
  {RIGHT_BACK_MOTOR,  FOC_MODE_POSITION_MODE,   0.0f,  14.0f, "RIGHT_BACK"},
  {LEFT_WALK_MOTOR,   FOC_MODE_SPEED_MODE,   -500.0f, 500.0f, "LEFT_WALK"},
  {RIGHT_WALK_MOTOR,  FOC_MODE_SPEED_MODE,   -500.0f, 500.0f, "RIGHT_WALK"},
};

// 外部变量声明
extern MotorHoming_t motors[6];

// 函数声明
void foc_init_motor_limits(void);
void multi_motor_homing_init(void);
void multi_motor_homing_start(void);
void multi_motor_homing_task(void);
uint8_t homing_is_all_done(void);
void set_motor_homing_config(uint8_t motor_id, MotorHoming_t* config);

const motor_config_t* get_motor_config(void);
void homing_set_motor_position(float position);
HomingState_t homing_get_motor_state(void);
MotorHoming_t* get_motor_homing_config(void);

#endif
