/*******************************************************************************
 * @file                LQ_ICM42688.c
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


#include "include.h"

#if 0

#if defined(ICM42688_USE_SOFT_SPI)
static Soft_SPI_cfg_t icm42688_spi_cfg;
#elif defined(ICM42688_USE_SOFT_I2C)
static Soft_I2C_cfg_t icm42688_i2c_cfg;
#endif

/*************************************************************************
 * @code    void icm42688_delay_ms(uint16_t ms)
 * @brief   延时.
 * @param   ms : 延时毫秒数.
 * @return  none.
 * @date    2025-12-26.
 * @example icm42688_delay_ms(100);
 *************************************************************************/
static void icm42688_delay_ms(uint16_t ms)
{
    delay_ms(ms);
}

/*************************************************************************
 * @code    void icm42688_read_n_reg(const uint8_t reg, uint8_t *buf, uint8_t len)
 * @brief   从寄存器读取 n 个数据.
 * @param   reg : 寄存器地址.
 * @param   buf : 读取数据存放的缓存区.
 * @param   len : 读取长度.
 * @return  none.
 * @date    2025-12-26.
 * @example 内部调用
 *************************************************************************/
void icm42688_read_n_reg(const uint8_t reg, uint8_t *buf, uint8_t len)
{
#if defined(ICM42688_USE_SOFT_I2C)
    soft_i2c_read_n_byte(&icm42688_i2c_cfg, reg, buf, len);
#elif defined(ICM42688_USE_SOFT_SPI)
    soft_spi_read_n_byte(&icm42688_spi_cfg, reg, buf, len);
#endif
}

/*************************************************************************
 * @code    void icm42688_write_reg(const uint8_t reg, const uint8_t value)
 * @brief   向寄存器写 1 个数据.
 * @param   reg   : 寄存器地址.
 * @param   value : 写入的数据.
 * @return  none.
 * @date    2025-12-26.
 * @example 内部调用
 *************************************************************************/
void icm42688_write_reg(const uint8_t reg, const uint8_t val)
{
#if defined(ICM42688_USE_SOFT_I2C)
    soft_i2c_write_n_byte(&icm42688_i2c_cfg, reg, &val, 1);
#elif defined(ICM42688_USE_SOFT_SPI)
    soft_spi_write_byte(&icm42688_spi_cfg, reg, val);
#endif
}

/*************************************************************************
 * @code    uint8_t icm42688_read_reg(const uint8_t reg)
 * @brief   从寄存器读 1 个数据.
 * @param   reg   : 寄存器地址.
 * @return  返回读取到的数据.
 * @date    2025-12-26.
 * @example 内部调用
 *************************************************************************/
uint8_t icm42688_read_reg(const uint8_t reg)
{
    uint8_t dat = 0;
#if defined(ICM42688_USE_SOFT_I2C)
    soft_i2c_read_n_byte(&icm42688_i2c_cfg, reg, &dat, 1);
#elif defined(ICM42688_USE_SOFT_SPI)
    dat = soft_spi_read_byte(&icm42688_spi_cfg, reg);
#endif
    return dat;
}

/*************************************************************************
 * @code    uint8_t icm42688_init(void)
 * @brief   初始化icm42688.
 * @param   none.
 * @return  成功返回0, 失败返回1.
 * @date    2025-12-26.
 * @note    初始化时调用
 *************************************************************************/
uint8_t icm42688_init(void)
{
    uint8_t res, add;
#if defined(ICM42688_USE_SOFT_I2C)
    gpio_init_pin(ICM42688_AD0_PIN, GPIO_Mode_Out_PP);
    gpio_write_pin(ICM42688_AD0_PIN, RESET);
    icm42688_i2c_cfg.scl  = ICM42688_I2C_SCL;
    icm42688_i2c_cfg.sda  = ICM42688_I2C_SDA;
    icm42688_i2c_cfg.addr = ICM42688_ADDR;
    soft_i2c_init(&icm42688_i2c_cfg);
#elif defined(ICM42688_USE_SOFT_SPI)
    icm42688_spi_cfg.sck  = ICM42688_SPI_SCK;
    icm42688_spi_cfg.miso = ICM42688_SPI_MISO;
    icm42688_spi_cfg.mosi = ICM42688_SPI_MOSI;
    icm42688_spi_cfg.cs   = ICM42688_SPI_CS;
    icm42688_spi_cfg.mode = Soft_SPI_Mode_2;
    soft_spi_init(&icm42688_spi_cfg);
#endif
    delay_ms(100);
    add = icm42688_read_reg(ICM42688_WHO_AM_I); // 读取ICM的ID

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);                // 设置 Bank 0
    icm42688_write_reg(ICM42688_DEVICE_CONFIG, ICM42688_BIT_SOFT_RESET);       // 芯片软复位
    icm42688_delay_ms(50); // 复位后等待至少1ms

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_1);                // 设置 Bank 1
    icm42688_write_reg(ICM42688_INTF_CONFIG4, ICM42688BIT_SPI_AP_4WIRE);      // 选择四线SPI模式
    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);                // 设置 Bank 0
    icm42688_write_reg(ICM42688_FIFO_CONFIG, ICM42688_BIT_FIFO_MODE_STREAM);   // 开启FIFO流式模式

    res = icm42688_read_reg(ICM42688_INT_SOURCE0);                             // 获取INT_SOURCE0寄存器的值
    icm42688_write_reg(ICM42688_INT_SOURCE0, 0x00);                            // 清除INT_SOURCE0寄存器的值
    icm42688_write_reg(ICM42688_FIFO_CONFIG2, 0x00);                           // 设置FIFO最低临界值
    icm42688_write_reg(ICM42688_FIFO_CONFIG3, 0x02);                           // 设置FIFO最高临界值
    icm42688_write_reg(ICM42688_INT_SOURCE0, res);
    icm42688_write_reg(ICM42688_FIFO_CONFIG1, 0x63);                           // 启用FIFO的加速器和陀螺仪数据
    res = icm42688_read_reg(ICM42688_SIGNAL_PATH_RESET) | ICM42688_BIT_FIFO_FLUSH;
    icm42688_write_reg(ICM42688_SIGNAL_PATH_RESET, res);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    icm42688_write_reg(ICM42688_INT_CONFIG, 0x36);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = (icm42688_read_reg(ICM42688_INT_SOURCE0)|ICM42688_BIT_FIFO_THS_INT1_EN);
    icm42688_write_reg(ICM42688_INT_SOURCE0, res);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = ((icm42688_read_reg(ICM42688_ACCEL_CONFIG0)&0x1F)|(ICM42688_BIT_ACCEL_UI_FS_SEL_16g));    // 16g
    icm42688_write_reg(ICM42688_ACCEL_CONFIG0, res);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = ((icm42688_read_reg(ICM42688_ACCEL_CONFIG0)&0xF0)|ICM42688_BIT_ACCEL_ODR_50Hz);
    icm42688_write_reg(ICM42688_ACCEL_CONFIG0, res);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = ((icm42688_read_reg(ICM42688_GYRO_CONFIG0)&0x1F)|(ICM42688_BIT_GYRO_UI_FS_SEL_2000dps)); // 2000
    icm42688_write_reg(ICM42688_GYRO_CONFIG0,res);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = ((icm42688_read_reg(ICM42688_GYRO_CONFIG0)&0xF0)|ICM42688_BIT_GYRO_ODR_50Hz);
    icm42688_write_reg(ICM42688_GYRO_CONFIG0, res);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = icm42688_read_reg(ICM42688_PWR_MGMT0)|(ICM42688_BIT_ACCEL_MODE_LN); // Accel on in LNM
    icm42688_write_reg(ICM42688_PWR_MGMT0, res);
    icm42688_delay_ms(1);

    icm42688_write_reg(ICM42688_REG_BANK_SEL, ICM42688_BANK_0);
    res = icm42688_read_reg(ICM42688_PWR_MGMT0)|(ICM42688_BIT_GYRO_MODE_LN); // Gyro on in LNM
    icm42688_write_reg(ICM42688_PWR_MGMT0, res);
    icm42688_delay_ms(1);

    return add;
}

/*************************************************************************
 * @code    int16_t icm42688_get_temperature(void)
 * @brief   读取温度数据.
 * @param   none.
 * @return  温度值(扩大了100倍).
 * @date    2025-12-26.
 * @example icm42688_get_temperature();
 *************************************************************************/
int16_t icm42688_get_temperature(void)
{
    uint8_t buf[3];
    short raw;
    float temp;
    icm42688_read_n_reg(ICM42688_TEMP_OUTH_REG, buf, 2);
    raw = ((uint16)buf[1] << 8) | buf[2];
    temp = 21 + ((double)raw) / 333.87;
    return (short)temp * 100;
}

/*************************************************************************
 * @code    void icm42688_get_gyroscope(int16_t *gx, int16_t *gy, int16_t *gz)
 * @brief   读取加速度融合数据.
 * @param   gx,gy,gz : 加速度三轴数据.
 * @return  none.
 * @date    2025-12-26.
 * @example icm42688_get_gyroscope(&gx, &gy, &gz);
 *************************************************************************/
void icm42688_get_gyroscope(int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[7];
    icm42688_read_n_reg(ICM42688_GYRO_XOUTH_REG, buf, 6);
    *gx = ((uint16)buf[1] << 8) | buf[2];
    *gy = ((uint16)buf[3] << 8) | buf[4];
    *gz = ((uint16)buf[5] << 8) | buf[6];
}

/*************************************************************************
 * @code    void icm42688_get_accelerometer(int16_t *ax, int16_t *ay, int16_t *az)
 * @brief   读取角速度融合数据.
 * @param   ax,ay,az : 角速度三轴数据.
 * @return  none.
 * @date    2025-12-26.
 * @example icm42688_get_accelerometer(&ax, &ay, &az);
 *************************************************************************/
void icm42688_get_accelerometer(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[7];
    icm42688_read_n_reg(ICM42688_ACCEL_XOUTH_REG, buf, 6);
    *ax = ((uint16)buf[1] << 8) | buf[2];
    *ay = ((uint16)buf[3] << 8) | buf[4];
    *az = ((uint16)buf[5] << 8) | buf[6];
}

/*************************************************************************
 * @code    void icm42688_get_raw_data(int16_t *ax, int16_t *ay, int16_t *az, int16_t *gx, int16_t *gy, int16_t *gz)
 * @brief   读取陀螺仪融合数据.
 * @param   ax,ay,az,gx,gy,gz : 角速度与加速度的原始数据.
 * @return  none.
 * @date    2025-12-26.
 * @example icm42688_get_raw_data(&ax, &ay, &az, &gx, &gy, &gz);
 *************************************************************************/
void icm42688_get_raw_data(int16_t *ax, int16_t *ay, int16_t *az, int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[15];
    icm42688_read_n_reg(ICM42688_ACCEL_XOUTH_REG, buf, 12);
    *ax=((uint16)buf[1]<<8)|buf[2];
    *ay=((uint16)buf[3]<<8)|buf[4];
    *az=((uint16)buf[5]<<8)|buf[6];
    *gx=((uint16)buf[7]<<8)|buf[8];
    *gy=((uint16)buf[9]<<8)|buf[10];
    *gz=((uint16)buf[11]<<8)|buf[12];
}

#endif //if0
