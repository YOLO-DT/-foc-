/**
 *******************************************************************************
 * @file    LQ_IMU_driver.c
 * @brief   LSM6DSR IMU驱动实现
 * @author  龙邱智能
 * @version V2.2
 * @date    2026-03-27
 * @note    支持LSM6DSR，加速度±2g，陀螺仪±2000dps
 *******************************************************************************
 */
#include "include.h"

/* SPI Context */
cy_stc_scb_spi_context_t spiCtx;

/*============================================================================
* SPI时钟设置
*============================================================================*/
static void SetPeripheFracDiv24_5(uint64_t targetFreq, uint64_t sourceFreq, uint8_t divNum)
{
    uint64_t temp = ((uint64_t)sourceFreq << 5ull);
    uint32_t divSetting;
    divSetting = (uint32_t)(temp / targetFreq);
    Cy_SysClk_PeriphSetFracDivider(
        Cy_SysClk_GetClockGroup(LQ_SPI_SCB_PCLK),
        CY_SYSCLK_DIV_24_5_BIT, divNum,
        (((divSetting >> 5ul) & 0x00000FFFul) - 1ul),
        (divSetting & 0x0000001Ful));
}

/*============================================================================
* 硬件SPI初始化
*============================================================================*/
static void SPI_Init(void)
{
    /* 时钟配置 - 24MHz源 */
    Cy_SysClk_PeriphAssignDivider(LQ_SPI_SCB_PCLK, CY_SYSCLK_DIV_24_5_BIT, 1u);
    SetPeripheFracDiv24_5(SCB_SPI_BAUDRATE * 16, 24000000ul, 1u);
    Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup(LQ_SPI_SCB_PCLK), CY_SYSCLK_DIV_24_5_BIT, 1u);

    /* 去初始化 */
    Cy_SCB_SPI_DeInit(LQ_SPI_SCB_TYPE);

    /* GPIO配置 */
    cy_stc_gpio_pin_config_t pin_cfg = {0};

    /* MISO */
    pin_cfg.driveMode = CY_GPIO_DM_HIGHZ;
    pin_cfg.hsiom = LQ_SPI_SCB_MISO_MUX;
    Cy_GPIO_Pin_Init(LQ_SPI_SCB_MISO_PORT, LQ_SPI_SCB_MISO_PIN, &pin_cfg);

    /* MOSI */
    pin_cfg.driveMode = CY_GPIO_DM_STRONG;
    pin_cfg.hsiom = LQ_SPI_SCB_MOSI_MUX;
    Cy_GPIO_Pin_Init(LQ_SPI_SCB_MOSI_PORT, LQ_SPI_SCB_MOSI_PIN, &pin_cfg);

    /* CLK */
    pin_cfg.driveMode = CY_GPIO_DM_STRONG;
    pin_cfg.hsiom = LQ_SPI_SCB_CLK_MUX;
    Cy_GPIO_Pin_Init(LQ_SPI_SCB_CLK_PORT, LQ_SPI_SCB_CLK_PIN, &pin_cfg);

    /* CS - GPIO软件控制 */
    pin_cfg.driveMode = CY_GPIO_DM_STRONG;
    pin_cfg.hsiom = HSIOM_SEL_GPIO;
    pin_cfg.outVal = 1;
    Cy_GPIO_Pin_Init(LQ_SPI_SCB_CS_PORT, LQ_SPI_SCB_CS_PIN, &pin_cfg);

    /* SPI配置 - MODE_3 (CPOL=1, CPHA=1) */
    cy_stc_scb_spi_config_t spi_cfg = {
        .spiMode = CY_SCB_SPI_MASTER,
        .subMode = CY_SCB_SPI_MOTOROLA,
        .sclkMode = CY_SCB_SPI_CPHA1_CPOL1,
        .oversample = 16,
        .rxDataWidth = 8,
        .txDataWidth = 8,
        .enableMsbFirst = true,
        .enableMisoLateSample = true,
        .enableTransferSeperation = false,
        .ssPolarity0 = 0,
    };

    Cy_SCB_SPI_Init(LQ_SPI_SCB_TYPE, &spi_cfg, &spiCtx);
    Cy_SCB_SPI_Enable(LQ_SPI_SCB_TYPE);
}

/*============================================================================
* IMU寄存器读写
*============================================================================*/
static uint8_t SPI_Transfer(uint8_t txData)
{
    uint8_t rxData = 0;

    /* 清空FIFO */
    Cy_SCB_SPI_ClearTxFifo(LQ_SPI_SCB_TYPE);
    Cy_SCB_SPI_ClearRxFifo(LQ_SPI_SCB_TYPE);

    /* 写入 */
    Cy_SCB_WriteArrayNoCheck(LQ_SPI_SCB_TYPE, &txData, 1);

    /* 等待完成 */
    while (Cy_SCB_GetNumInRxFifo(LQ_SPI_SCB_TYPE) == 0);

    /* 读取 */
    Cy_SCB_ReadArrayNoCheck(LQ_SPI_SCB_TYPE, &rxData, 1);

    return rxData;
}

static uint8_t IMU_Read_Byte(uint8_t addr)
{
    uint8_t data;
    SPI_CS_L();
    SPI_Transfer(addr | 0x80);
    data = SPI_Transfer(0x00);
    SPI_CS_H();
    return data;
}

static void IMU_Write_Byte(uint8_t reg, uint8_t data)
{
    SPI_CS_L();
    SPI_Transfer(reg & 0x7F);
    SPI_Transfer(data);
    SPI_CS_H();
}

static void IMU_Read_Len(uint8_t reg, uint8_t len, uint8_t *buf)
{
    uint8_t i;
    SPI_CS_L();
    SPI_Transfer(reg | 0x80);
    for (i = 0; i < len; i++) {
        buf[i] = SPI_Transfer(0x00);
    }
    SPI_CS_H();
}

/*============================================================================
* IMU初始化 - LSM6DSR
*============================================================================*/
void IMU_Init(void)
{
    uint8_t res;
    
    SPI_Init();
    delay_ms(100);
    
    res = IMU_Read_Byte(LSM6DSR_WHO_AM_I);
    lq_printf("\n [IMU] ID = 0x%02X", res);
    
    if (res != LSM6DSR_WHO_AM_I_VAL) {
        lq_printf("\n [IMU] ERROR!");
        return;
    }
    
    /* ★★★ 加速度计配置 - ±8g ★★★ */
    /* CTRL1_XL: ODR_XL=0100(104Hz), FS_XL=11(±8g) */
    IMU_Write_Byte(LSM6DSR_CTRL1_XL, 0x43);   /* 0x40 | 0x03 = 104Hz, ±8g */
    
    /* CTRL8_XL: 低通滤波 */
    IMU_Write_Byte(LSM6DSR_CTRL8_XL, 0x09);
    
    /* 使能XYZ轴 */
    IMU_Write_Byte(LSM6DSR_CTRL9_XL, 0x38);
    
    /* ★★★ 陀螺仪配置 - ±1000dps ★★★ */
    /* CTRL2_G: ODR_G=0100(104Hz), FS_G=01(±1000dps) */
    IMU_Write_Byte(LSM6DSR_CTRL2_G, 0x54);    /* 0x50 | 0x04 = 104Hz, ±1000dps */
    
    /* 其他配置保持不变 */
    IMU_Write_Byte(LSM6DSR_CTRL6_C, 0x50);
    IMU_Write_Byte(LSM6DSR_CTRL7_G, 0x80);
    IMU_Write_Byte(LSM6DSR_CTRL10_C, 0x38);
    IMU_Write_Byte(LSM6DSR_INT2_CTRL, 0x03);
    
    delay_ms(50);
}

/*============================================================================
* 全局变量
*============================================================================*/
int32_t s_imu_gyro_bias_x = 0;
int32_t s_imu_gyro_bias_y = 0;
int32_t s_imu_gyro_bias_z = 0;

/*============================================================================
* 获取IMU原始数据 - LSM6DSR
*============================================================================*/
void IMU_Get_Data(Gyroscope_data_t *data)
{
    uint8_t buf[14];  /* 14字节: 6(GYR) + 6(ACC) + 2(TEMP) */

    /* 读取所有数据 - 从GYRO起始地址连续读取 */
    IMU_Read_Len(LSM6DSR_OUTX_L_G, 14, buf);

    /* -------------------------------------------------------
     * LSM6DSR 数据格式: Little Endian (低字节在前)
     * 寄存器地址: 0x22 开始
     * buf[0]  = OUTX_L_G (Gyro X 低字节)
     * buf[1]  = OUTX_H_G (Gyro X 高字节)
     * buf[2]  = OUTY_L_G (Gyro Y 低字节)
     * buf[3]  = OUTY_H_G (Gyro Y 高字节)
     * buf[4]  = OUTZ_L_G (Gyro Z 低字节)
     * buf[5]  = OUTZ_H_G (Gyro Z 高字节)
     * buf[6]  = OUTX_L_XL (Acc X 低字节)
     * buf[7]  = OUTX_H_XL (Acc X 高字节)
     * ... 以此类推
     * ------------------------------------------------------- */
    data->gyrox = (int16_t)((buf[1] << 8) | buf[0]);
    data->gyroy = (int16_t)((buf[3] << 8) | buf[2]);
    data->gyroz = (int16_t)((buf[5] << 8) | buf[4]);
    data->accx  = (int16_t)((buf[7] << 8) | buf[6]);
    data->accy  = (int16_t)((buf[9] << 8) | buf[8]);
    data->accz  = (int16_t)((buf[11] << 8) | buf[10]);
}

/*============================================================================
* 陀螺仪零偏校准
*============================================================================*/
void IMU_Calibrate_ZeroBias(void)
{
    int32_t sum_x = 0, sum_y = 0, sum_z = 0;
    uint16_t i;
    Gyroscope_data_t raw;

    lq_printf("\n [CAL] Gyro calibration start...");

    /* 先清零 */
    s_imu_gyro_bias_x = 0;
    s_imu_gyro_bias_y = 0;
    s_imu_gyro_bias_z = 0;

    for (i = 0; i < 200; i++) {
        IMU_Get_Data(&raw);
        sum_x += raw.gyrox;
        sum_y += raw.gyroy;
        sum_z += raw.gyroz;

        /* 延时约 2ms */
        volatile uint32_t k = 60000;
        while (k--) { __NOP(); }
    }

    s_imu_gyro_bias_x = sum_x / 200;
    s_imu_gyro_bias_y = sum_y / 200;
    s_imu_gyro_bias_z = sum_z / 200;

    lq_printf("\n [CAL] BIAS: x=%ld, y=%ld, z=%ld",
              s_imu_gyro_bias_x, s_imu_gyro_bias_y, s_imu_gyro_bias_z);
}

/*============================================================================
* 读取校准后数据（减零偏）
*============================================================================*/
void IMU_Read_CaliRaw(Gyroscope_data_t *raw)
{
    uint8_t buf[14];

    IMU_Read_Len(LSM6DSR_OUTX_L_G, 14, buf);

    raw->gyrox = (int16_t)((buf[1] << 8) | buf[0]);
    raw->gyroy = (int16_t)((buf[3] << 8) | buf[2]);
    raw->gyroz = (int16_t)((buf[5] << 8) | buf[4]);
    raw->accx  = (int16_t)((buf[7] << 8) | buf[6]);
    raw->accy  = (int16_t)((buf[9] << 8) | buf[8]);
    raw->accz  = (int16_t)((buf[11] << 8) | buf[10]);

    /* 减去零偏 */
    raw->gyrox -= s_imu_gyro_bias_x;
    raw->gyroy -= s_imu_gyro_bias_y;
    raw->gyroz -= s_imu_gyro_bias_z;
}

/*============================================================================
* 获取IMU ID
*============================================================================*/
uint8_t IMU_Get_ID(void)
{
    return IMU_Read_Byte(LSM6DSR_WHO_AM_I);
} 

/*============================================================================
* 测试函数
*============================================================================*/
void Test_IMU(void)
{
    uint16_t cnt = 0;
    for (;;) {
        IMU_Read_Calculation();
        
        if (++cnt > 100) {
            cnt = 0;
            lq_printf("\n [RAW] ax=%d, ay=%d, az=%d, gx=%d, gy=%d, gz=%d",
                      IMU_data.accx, IMU_data.accy, IMU_data.accz,
                      IMU_data.gyrox, IMU_data.gyroy, IMU_data.gyroz);
            lq_printf("\n [ANG] pitch=%.2f, roll=%.2f, yaw=%.2f",
                      g_angles.pitch, g_angles.roll, g_angles.yaw);
            LED_Ctrl(LEDG, RVS);
        }
        delay_ms(2);
    }
}