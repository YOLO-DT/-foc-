/**
 *******************************************************************************
 * @file    LQ_IMU_driver.h
 * @brief   LSM6DSR IMU驱动头文件
 * @author  龙邱智能
 * @version V2.2
 * @date    2026-03-27
 *******************************************************************************
 */
#ifndef __LQ_IMU_DRIVER_H__
#define __LQ_IMU_DRIVER_H__

#include "include.h"

/*============================================================================
* 硬件SPI引脚定义
*============================================================================*/
#define LQ_SPI_SCB_TYPE      SCB4
#define LQ_SPI_SCB_MISO_PORT GPIO_PRT0
#define LQ_SPI_SCB_MISO_PIN  2
#define LQ_SPI_SCB_MISO_MUX  P0_2_SCB4_SPI_MISO
#define LQ_SPI_SCB_MOSI_PORT GPIO_PRT0
#define LQ_SPI_SCB_MOSI_PIN  3
#define LQ_SPI_SCB_MOSI_MUX  P0_3_SCB4_SPI_MOSI
#define LQ_SPI_SCB_CLK_PORT  GPIO_PRT1
#define LQ_SPI_SCB_CLK_PIN   0
#define LQ_SPI_SCB_CLK_MUX   P1_0_SCB4_SPI_CLK
#define LQ_SPI_SCB_CS_PORT   GPIO_PRT1
#define LQ_SPI_SCB_CS_PIN    1
#define LQ_SPI_SCB_PCLK      PCLK_SCB4_CLOCK

/* CS引脚宏 */
#define SPI_CS_L()  Cy_GPIO_Clr(LQ_SPI_SCB_CS_PORT, LQ_SPI_SCB_CS_PIN)
#define SPI_CS_H()  Cy_GPIO_Set(LQ_SPI_SCB_CS_PORT, LQ_SPI_SCB_CS_PIN)

/* SPI波特率 */
#define SCB_SPI_BAUDRATE  5000000ul   /* 5MHz */

/*============================================================================
* LSM6DSR 寄存器定义
*============================================================================*/
#define LSM6DSR_WHO_AM_I        0x0F    /* 设备ID寄存器 */
#define LSM6DSR_WHO_AM_I_VAL    0x6B    /* 设备ID值 */
//
///* 加速度计寄存器 */
//#define LSM6DSR_CTRL1_XL        0x10    /* 加速度配置: ODR, 量程 */
//#define LSM6DSR_CTRL9_XL        0x18    /* 加速度轴使能 */
//
///* 陀螺仪寄存器 */
//#define LSM6DSR_CTRL2_G         0x11    /* 陀螺仪配置: ODR, 量程 */
//#define LSM6DSR_CTRL6_C         0x15    /* 陀螺仪模式 */
//#define LSM6DSR_CTRL7_G         0x16    /* 陀螺仪高性能 */
//#define LSM6DSR_CTRL10_C       0x19    /* 陀螺仪轴使能 */
//
///* 中断寄存器 */
//#define LSM6DSR_INT2_CTRL      0x0E    /* INT2 中断控制 */
//
///* 状态寄存器 */
//#define LSM6DSR_STATUS_REG     0x1E
//
///* 数据输出寄存器 */
//#define LSM6DSR_OUT_TEMP_L      0x20    /* 温度低字节 */
//#define LSM6DSR_OUT_TEMP_H      0x21

#define LSM6DSR_OUTX_L_G        0x22    /* 陀螺仪 X 低字节 */
#define LSM6DSR_OUTX_H_G        0x23
#define LSM6DSR_OUTY_L_G        0x24
#define LSM6DSR_OUTY_H_G        0x25
#define LSM6DSR_OUTZ_L_G        0x26
#define LSM6DSR_OUTZ_H_G        0x27

#define LSM6DSR_OUTX_L_XL       0x28    /* 加速度 X 低字节 */
#define LSM6DSR_OUTX_H_XL       0x29
#define LSM6DSR_OUTY_L_XL       0x2A
#define LSM6DSR_OUTY_H_XL       0x2B
#define LSM6DSR_OUTZ_L_XL       0x2C
#define LSM6DSR_OUTZ_H_XL       0x2D

/*============================================================================
* LSM6DSR 参数
*============================================================================*/
#define LSM6DSR_ACC_SENSITIVITY_2G    0.061f   /* ±2g:  0.061 mg/LSB */
#define LSM6DSR_ACC_SENSITIVITY_16G   0.488f   /* ±16g: 0.488 mg/LSB */
#define LSM6DSR_ACC_SENSITIVITY_4G    0.122f   /* ±4g:  0.122 mg/LSB */
#define LSM6DSR_ACC_SENSITIVITY_8G    0.244f   /* ±8g:  0.244 mg/LSB */

#define LSM6DSR_GYRO_SENSITIVITY_125DPS   4.375f    /* ±125dps:  4.375 LSB/(°/s) */
#define LSM6DSR_GYRO_SENSITIVITY_250DPS   8.750f    /* ±250dps:  8.750 LSB/(°/s) */
#define LSM6DSR_GYRO_SENSITIVITY_500DPS   17.50f    /* ±500dps:  17.50 LSB/(°/s) */
#define LSM6DSR_GYRO_SENSITIVITY_1000DPS  35.0f     /* ±1000dps: 35.0 LSB/(°/s) */
#define LSM6DSR_GYRO_SENSITIVITY_2000DPS  70.0f     /* ±2000dps: 70.0 LSB/(°/s) */

/*============================================================================
* 外部变量声明
*============================================================================*/
extern int32_t s_imu_gyro_bias_x;
extern int32_t s_imu_gyro_bias_y;
extern int32_t s_imu_gyro_bias_z;
extern Gyroscope_data_t IMU_data;
extern Euler_angles_t g_angles;

/*============================================================================
* 外部函数声明
*============================================================================*/
void IMU_Init(void);
void IMU_Get_Data(Gyroscope_data_t *data);
void IMU_Read_CaliRaw(Gyroscope_data_t *raw);
void IMU_Calibrate_ZeroBias(void);
uint8_t IMU_Get_ID(void);
void Test_IMU(void);

void IMU_Data_Filter(Gyroscope_data_t *imus);
void IMU_Calculation(Gyroscope_data_t *imus, Euler_angles_t *angles);
void IMU_Reset(void);
int16_t IMU_Get_raw_gy(void);

/*============================================================================
* 数学常数
*============================================================================*/
#ifndef M_PI
#define M_PI    3.1415926538f
#endif

#endif /* __LQ_IMU_DRIVER_H__ */