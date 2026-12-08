/**
 *******************************************************************************
 * @file    LQ_Gyroscope_Calculation.h
 * @brief   陀螺仪姿态解算库头文件
 * @author  龙邱智能
 * @version V1.0
 * @date    2025
 * @note    Mahony AHRS算法
 *******************************************************************************
 */

#ifndef __LQ_GYROSCOPE__H__
#define __LQ_GYROSCOPE__H__

#include "include.h"

/*============================================================================
* 静态变量
*============================================================================*/
#define SAMPLE_FREQ    500.0f        // 采样频率 500Hz，对应2ms定时器

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// 加速度计参数
#define ACCEL_RANGE    2.0f          // 加速度计量程 ±2g
#define ACCEL_SENSITIVITY 16384.0f   // 2g量程的灵敏度：16384 LSB/g

// 陀螺仪参数
#define GYRO_RANGE     2000.0f       // 陀螺仪量程 ±2000dps
#define GYRO_SENSITIVITY  70.0f      // 2000dps量程的灵敏度：70 LSB/dps

// 滤波器参数
// #define FILTER_ALPHA   0.5f    // ❌ 旧: 几乎无滤波
#define FILTER_ALPHA   0.08f       // ✅ 新: τ≈12周期=24ms, 有效抑制振动
#define MOVING_AVG_SIZE 5           // 移动平均窗口大小

typedef struct
{
    short accx; // 加速度原始数据
    short accy;
    short accz;
    short gyrox;// 陀螺仪原始数据
    short gyroy;
    short gyroz;
} Gyroscope_data_t;

typedef struct
{
    float pitch; // 俯仰角
    float roll;  // 横滚角
    float yaw;   // 偏航角
} Euler_angles_t;

// 滤波器数据结构
typedef struct {
    float ax_buffer[MOVING_AVG_SIZE];
    float ay_buffer[MOVING_AVG_SIZE];
    float az_buffer[MOVING_AVG_SIZE];
    float gx_buffer[MOVING_AVG_SIZE];
    float gy_buffer[MOVING_AVG_SIZE];
    float gz_buffer[MOVING_AVG_SIZE];
    int buffer_index;
    int buffer_filled;
} FilterData;

extern Euler_angles_t g_angles;
extern Gyroscope_data_t IMU_data;

static FilterData filter_data = {0};

// Mahony AHRS 相关
extern volatile float mahony_twoKp, mahony_twoKi;
extern volatile float mahony_q0, mahony_q1, mahony_q2, mahony_q3;
extern volatile float mahony_integralFBx, mahony_integralFBy, mahony_integralFBz;

// Mahony AHRS 相关函数定义
void MahonyAHRSupdateIMU(float gx, float gy, float gz, float ax, float ay, float az);
float mahony_invSqrt(float x);  // 平方根倒数
void mahony_quaternionToEuler(float q0, float q1, float q2, float q3, Euler_angles_t* angles);

// 数据滤波函数
void Calculation_Init(void);            // 初始化滤波器
void IMU_Data_Filter(Gyroscope_data_t *raw_data); // 陀螺仪数据滤波

// 姿态计算函数
void IMU_Get_data(Gyroscope_data_t *IMU_data,float aacx,float aacy,float aacz,short gyrox,short gyroy,short gyroz);
void IMU_Calculation(Gyroscope_data_t *IMU_data, Euler_angles_t *angles);
void IMU_Read_Calculation(void);

#endif /* SRC_USER_GYROSCOPE_CALCULATION_H_ */
