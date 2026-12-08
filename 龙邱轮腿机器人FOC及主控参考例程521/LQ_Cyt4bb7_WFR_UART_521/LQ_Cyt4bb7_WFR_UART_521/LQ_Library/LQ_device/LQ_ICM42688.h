/*******************************************************************************
 * @file                LQ_ICM42688.h
 * @brief               本文件是LQ_CYT4BB7_Library 软件开源库文件的一部分
 * @copyright           版权所有 (C) 2025-2026 北京龙邱科技有限公司
 * @website             http://www.lqist.cn
 * @taobao              http://longqiu.taobao.com
 *
 * @description         龙邱科技 CYT4BB7核心板驱动库声明
 *
 * 开发环境配置:
 *   - 使用环境 : IAR Systems 9.40.1
 *   - 目标芯片 : CYT4BB7 (Dual Core M7, cFlash:4MB wFlash:256KB RAM:758KB 144Pins)
 *   - 外置晶振 : 16.000MHz
 *   - 系统PLL  : 100MHz + 250MHz + 250MHz
 *
 * 本文件遵循GPL-3.0开源协议发布，旨在为CYT4BB7芯片嵌入式系统设计提供快速上手开发基于CYT4BB7的应用程序的参考实现
 * 商业用途（包括单位使用）需提前联系作者获得授权
 *
 * GPL-3.0 许可证声明摘要:
 * 1. 允许自由使用、修改、分发本软件
 * 2. 分发修改后的版本时，必须以相同许可证发布
 * 3. 必须保留原始版权声明和许可证信息
 * 4. 不提供任何担保，使用风险自负
 * 5. 完整协议文本请参见项目根目录 LICENSE 文件
 *
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026年3月24日
 *******************************************************************************/
#ifndef __LQ_ICM42688_H
#define __LQ_ICM42688_H

#include "Config.h"

#if 0

#define ICM42688_USE_SOFT_I2C       // 使用软件 I2C 通信
// #define ICM42688_USE_SOFT_SPI       // 使用软件 SPI 通信


#if defined(ICM42688_USE_SOFT_I2C)  // 使用软件 I2C 时所用的引脚
#define ICM42688_I2C_SCL            P8_7
#define ICM42688_I2C_SDA            P8_5
#elif defined(ICM42688_USE_SOFT_SPI)// 使用软件 SPI 时所用的引脚
#define ICM42688_SPI_SCK            P8_7
#define ICM42688_SPI_MISO           P8_6
#define ICM42688_SPI_MOSI           P8_5
#define ICM42688_SPI_CS             P8_4
#endif

// ICM42688内部寄存器
typedef enum
{
    ICM42688_AD0_PIN                     = P8_6,
    ICM42688_AD0                         = 0,
    ICM42688_BASE_ADDR                   = 0x34,        // 6 位器件基础地址
    ICM42688_ADDR                        = (ICM42688_BASE_ADDR << 1) + ICM42688_AD0,
    ICM42688_ID	                         = 0x47,
    ICM42688_WHO_AM_I                    = 0X75,        // 器件ID寄存器

    ICM42688_REG_BANK_SEL                = 0x76,        // 切换配置寄存器的寄存器
    ICM42688_BANK_0                      = 0 << 0,      // 选择BANK0
    ICM42688_BANK_1                      = 1 << 0,      // 选择BANK1
    ICM42688_BANK_2                      = 2 << 0,      // 选择BANK2
    ICM42688_BANK_3                      = 3 << 0,      // 选择BANK3

    ICM42688_DEVICE_CONFIG               = 0x11,        // 配置寄存器
    ICM42688_BIT_SPI_MODE                = 1 << 4,      // SPI模式选择(0-模式0或3; 1-模式1或2))
    ICM42688_BIT_SOFT_RESET              = 1 << 0,      // 软复位

    ICM42688_INTF_CONFIG4                = 0x7A,
    ICM42688BIT_SPI_AP_4WIRE             = 1 << 1,      // 0->三线SPI模式; 1->四线SPI模式

    ICM42688_FIFO_CONFIG                 = 0x16,        // FIFO配置寄存器
    ICM42688_BIT_FIFO_MODE_MASK          = 0x03 << 6,   // FIFO模式控制位掩码
    ICM42688_BIT_FIFO_MODE_BYPASS        = 0x00 << 6,   // FIFO默认模式(不开启)
    ICM42688_BIT_FIFO_MODE_STREAM        = 0x01 << 6,   // FIFO流式模式
    ICM42688_BIT_FIFO_MODE_SNAPSHOT      = 0x02 << 6,   // FIFO装满停止

    ICM42688_INT_SOURCE0                 = 0x65,
    ICM42688_BIT_UI_FSYNC_INT1_EN        = 1 << 6,
    ICM42688_BIT_PLL_RDY_INT1_EN         = 1 << 5,
    ICM42688_BIT_RESET_DONE_INT1_EN      = 1 << 4,
    ICM42688_BIT_UI_DRDY_INT1_EN         = 1 << 3,
    ICM42688_BIT_FIFO_THS_INT1_EN        = 1 << 2,      // FIFO 阈值中断
    ICM42688_BIT_FIFO_FULL_INT1_EN       = 1 << 1,
    ICM42688_BIT_UI_AGC_RDY_INT1_EN      = 1 << 0,

    ICM42688_FIFO_CONFIG1                = 0x5F,
    ICM42688_BIT_FIFO_RESUME_PARTIAL     = 1 << 6,
    ICM42688_BIT_FIFO_WM_GT_TH           = 1 << 5,
    ICM42688_BIT_FIFO_HIRES_EN           = 1 << 4,
    ICM42688_BIT_FIFO_TMST_FSYNC_EN      = 1 << 3,
    ICM42688_BIT_FIFO_TEMP_EN            = 1 << 2,
    ICM42688_BIT_FIFO_GYRO_EN            = 1 << 1,
    ICM42688_BIT_FIFO_ACCEL_EN           = 1 << 0,

    ICM42688_FIFO_CONFIG2                = 0x60,
    ICM42688_FIFO_CONFIG3                = 0x61,

    ICM42688_SIGNAL_PATH_RESET           = 0x4B,
    ICM42688_BIT_FIFO_FLUSH              = 1 << 1,

    ICM42688_INT_CONFIG                  = 0x14,
    ICM42688_BIT_INT2_MODE               = 1 << 5,
    ICM42688_BIT_INT2_DRIVE_CIRCUIT      = 1 << 4,
    ICM42688_BIT_INT2_POLARITY           = 1 << 3,
    ICM42688_BIT_INT1_MODE               = 1 << 2,
    ICM42688_BIT_INT1_DRIVE_CIRCUIT      = 1 << 1,
    ICM42688_BIT_INT1_POLARITY           = 1 << 0,

    ICM42688_ACCEL_CONFIG0               = 0x50,
    ICM42688_BIT_ACCEL_UI_FS_SEL_SHIFT   = 5,
    ICM42688_BIT_ACCEL_UI_FS_SEL_16g     = 0x00 << ICM42688_BIT_ACCEL_UI_FS_SEL_SHIFT,
    ICM42688_BIT_ACCEL_UI_FS_SEL_8g      = 0x01 << ICM42688_BIT_ACCEL_UI_FS_SEL_SHIFT,
    ICM42688_BIT_ACCEL_UI_FS_SEL_4g      = 0x02 << ICM42688_BIT_ACCEL_UI_FS_SEL_SHIFT,
    ICM42688_BIT_ACCEL_UI_FS_SEL_2g      = 0x03 << ICM42688_BIT_ACCEL_UI_FS_SEL_SHIFT,
    ICM42688_BIT_ACCEL_UI_FS_SEL_MASK    = 0x07 << ICM42688_BIT_ACCEL_UI_FS_SEL_SHIFT,
    ICM42688_BIT_ACCEL_ODR_32KHz         = 0x01 << 0,
    ICM42688_BIT_ACCEL_ODR_16KHz         = 0x02 << 0,
    ICM42688_BIT_ACCEL_ODR_8KHz          = 0x03 << 0,
    ICM42688_BIT_ACCEL_ODR_4KHz          = 0x04 << 0,
    ICM42688_BIT_ACCEL_ODR_2KHz          = 0x05 << 0,
    ICM42688_BIT_ACCEL_ODR_1KHz          = 0x06 << 0,
    ICM42688_BIT_ACCEL_ODR_200Hz         = 0x07 << 0,
    ICM42688_BIT_ACCEL_ODR_100Hz         = 0x08 << 0,
    ICM42688_BIT_ACCEL_ODR_50Hz          = 0x09 << 0,
    ICM42688_BIT_ACCEL_ODR_NONFLAME_MASK = 0x0F << 0,

    ICM42688_GYRO_CONFIG0                = 0x4F,
    ICM42688_BIT_GYRO_UI_FS_SEL_SHIFT    = 5,
    ICM42688_BIT_GYRO_UI_FS_SEL_2000dps  = 0x00 << ICM42688_BIT_GYRO_UI_FS_SEL_SHIFT,
    ICM42688_BIT_GYRO_UI_FS_SEL_1000dps  = 0x01 << ICM42688_BIT_GYRO_UI_FS_SEL_SHIFT,
    ICM42688_BIT_GYRO_UI_FS_SEL_500dps   = 0x02 << ICM42688_BIT_GYRO_UI_FS_SEL_SHIFT,
    ICM42688_BIT_GYRO_UI_FS_SEL_250dps   = 0x03 << ICM42688_BIT_GYRO_UI_FS_SEL_SHIFT,
    ICM42688_BIT_GYRO_UI_FS_SEL_MASK     = 0x07 << ICM42688_BIT_GYRO_UI_FS_SEL_SHIFT,
    ICM42688_BIT_GYRO_ODR_32KHz          = 0x01 << 0,
    ICM42688_BIT_GYRO_ODR_16KHz          = 0x02 << 0,
    ICM42688_BIT_GYRO_ODR_8KHz           = 0x03 << 0,
    ICM42688_BIT_GYRO_ODR_4KHz           = 0x04 << 0,
    ICM42688_BIT_GYRO_ODR_2KHz           = 0x05 << 0,
    ICM42688_BIT_GYRO_ODR_1KHz           = 0x06 << 0,
    ICM42688_BIT_GYRO_ODR_200Hz          = 0x07 << 0,
    ICM42688_BIT_GYRO_ODR_100Hz          = 0x08 << 0,
    ICM42688_BIT_GYRO_ODR_50Hz           = 0x09 << 0,
    ICM42688_BIT_GYRO_ODR_NONFLAME_MASK  = 0x0F << 0,

    ICM42688_PWR_MGMT0                   = 0x4E,
    // ICM42688_BIT_TEMP_DIS                = 1 << 5,
    ICM42688_BIT_IDLE                    = 1 << 4,
    ICM42688_BIT_GYRO_MODE_MASK          = 0x03 << 2,
    ICM42688_BIT_GYRO_MODE_OFF           = 0x00 << 2,
    ICM42688_BIT_GYRO_MODE_STANDBY       = 0x01 << 2,
    // ICM42688_BIT_GYRO_MODE_LP            = 0x02 << 2,
    ICM42688_BIT_GYRO_MODE_LN            = 0x03 << 2,
    ICM42688_BIT_ACCEL_MODE_MASK         = 0x03 << 0,
    ICM42688_BIT_ACCEL_MODE_OFF          = 0x00 << 0,
    ICM42688_BIT_ACCEL_MODE_LP           = 0x02 << 0,
    ICM42688_BIT_ACCEL_MODE_LN           = 0x03 << 0,
    ICM42688_TMST_CONFIG                 = 0x54,
    ICM42688_BIT_TMST_TO_REGS_EN         = 1 << 4,
    ICM42688_BIT_TMST_RES                = 1 << 3,
    ICM42688_BIT_TMST_DELTA_EN           = 1 << 2,
    ICM42688_BIT_TMST_FSYNC_EN           = 1 << 1,
    ICM42688_BIT_TMST_EN                 = 1 << 0,
    ICM42688_FSYNC_CONFIG                = 0x62,
    ICM42688_BIT_FSYNC_UI_SEL_MASK       = 0x07 << 4,
    ICM42688_BIT_FSYNC_UI_SEL_TAG_TEMP   = 0x01 << 4,
    ICM42688_BIT_FSYNC_UI_FLAG_CLEAR_SEL = 1 << 1,
    ICM42688_BIT_FSYNC_POLARITY          = 1 << 0,
    ICM42688_INT_CONFIG0                 = 0x63,
    ICM42688_INT_CONFIG1                 = 0x64,
    ICM42688_BIT_INT_ASY_RST_DISABLE     = 0x10,
    ICM42688_FIFO_BYTE_COUNT_H_RES       = 0x2E,
    ICM42688_FIFO_BYTE_COUNT_L_RES       = 0x2F,
    ICM42688_FIFO_ACCEL_EN               = 0x40,
    ICM42688_FIFO_GYRO_EN                = 0x20,
    ICM42688_FIFO_DATA_PORT              = 0x30,
    ICM42688_TEMP_OUTH_REG               = 0X1D,        // 温度值高八位寄存器
    ICM42688_TEMP_OUTL_REG               = 0X1E,        // 温度值低八位寄存器
    ICM42688_GYRO_XOUTH_REG              = 0X25,        // 陀螺仪X轴值高八位寄存器
    ICM42688_GYRO_XOUTL_REG              = 0X26,        // 陀螺仪X轴值低八位寄存器
    ICM42688_GYRO_YOUTH_REG              = 0X27,        // 陀螺仪Y轴值高八位寄存器
    ICM42688_GYRO_YOUTL_REG              = 0X28,        // 陀螺仪Y轴值低八位寄存器
    ICM42688_GYRO_ZOUTH_REG              = 0X29,        // 陀螺仪Z轴值高八位寄存器
    ICM42688_GYRO_ZOUTL_REG              = 0X2A,        // 陀螺仪Z轴值低八位寄存器
    ICM42688_ACCEL_XOUTH_REG             = 0X1F,        // 加速度值,X轴高八位寄存器
    ICM42688_ACCEL_XOUTL_REG             = 0X20,        // 加速度值,X轴低八位寄存器
    ICM42688_ACCEL_YOUTH_REG             = 0X21,        // 加速度值,Y轴高八位寄存器
    ICM42688_ACCEL_YOUTL_REG             = 0X22,        // 加速度值,Y轴低八位寄存器
    ICM42688_ACCEL_ZOUTH_REG             = 0X23,        // 加速度值,Z轴高八位寄存器
    ICM42688_ACCEL_ZOUTL_REG             = 0X24,        // 加速度值,Z轴低八位寄存器
} ICM42688_Reg_t;

/* 初始化icm42688 */
uint8_t icm42688_init(void);

/* 读取温度数据 */
int16_t icm42688_get_temperature(void);
/* 加速度三轴数据 */
void icm42688_get_gyroscope(int16_t *gx, int16_t *gy, int16_t *gz);
/* 读取角速度三轴数据 */
void icm42688_get_accelerometer(int16_t *ax, int16_t *ay, int16_t *az);
/* 读取角速度与加速度的原始数据 */
void icm42688_get_raw_data(int16_t *ax, int16_t *ay, int16_t *az, int16_t *gx, int16_t *gy, int16_t *gz);


#endif   // if0
#endif

