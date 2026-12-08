/*******************************************************************************
 * @file                LQ_Hard_I2C.h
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

#ifndef _LQ_I2C_H
#define _LQ_I2C_H

#include "cy_project.h"
#include "cyip_coredefines.h"
#include <stdarg.h>
#include "LQ_GPIO.h"
#include "Config.h"

extern cy_stc_scb_i2c_context_t Scb_I2C_Context[11];  // I2C 上下文内容
#define  i2c_timeout            (200)   // 通信超时时间，单位ms

/*=======================================================================
 * I2C回调机制定义
 *=======================================================================*/

/**
 * @brief 串口事件回调函数类型
 * @param events I2C事件标志 (CY_SCB_I2C_*_EVENT)
 * @param channel I2C通道号 (0-10)
 * @note 回调函数在中断上下文中执行，请保持简短高效
 */
typedef void (*LQ_I2C_Callback_t)(uint32_t events, uint8_t channel);


/* 获取I2C对应GPIO 端口 */
#define I2C_GetPort(GPIO_NAME)  ((GPIO_NAME >> 4) & 0xFF)
/* 获取IC2C对应GPIO 引脚 */
#define I2C_GetPin(GPIO_NAME)   ((GPIO_NAME >> 0) & 0xF)
/* 获取C2C对应 复用 */
#define I2C_GetHsiom(GPIO_NAME) ((GPIO_NAME >> 12) & 0xFF)
/* 获取I2C对应SCB号 */
#define I2C_GetSCB(GPIO_NAME)   ((GPIO_NAME >> 20) & 0xF)

typedef enum
{
    /*
    自编码：  根据SDA引脚编号确定 SCB hsiom port pin,仅I2C0 hsiom=14,其他为18
    SCB hsiom port pin
    0    00    00   0
    */
    I2C0_SDA_P00_3 = 0x00E003, //  引脚SCB0   hsiom 14   P00_3
    I2C0_SDA_P01_1 = 0x00E011, //  引脚SCB0   hsiom 14   P01_1

    I2C1_SDA_P18_1 = 0x112121, //  引脚SCB1   hsiom 18   P18_1
    I2C1_SDA_P20_4 = 0x112144, //  引脚SCB1   hsiom 18   P20_4 (仅QFN176才有)

    I2C2_SDA_P14_1 = 0x2120E1,
    I2C2_SDA_P19_1 = 0x212131,

    I2C3_SDA_P13_1 = 0x3120D1,
    I2C3_SDA_P17_2 = 0x312112,

    I2C4_SDA_P06_1 = 0x412061,
    I2C4_SDA_P10_1 = 0x4120A1,

    I2C5_SDA_P04_1 = 0x512041,
    I2C5_SDA_P07_1 = 0x512071,

    I2C6_SDA_P03_1 = 0x612031,
    I2C6_SDA_P22_1 = 0x612161,

    I2C7_SDA_P00_0 = 0x712000,
    I2C7_SDA_P02_1 = 0x712021,
    I2C7_SDA_P23_1 = 0x712171,

    I2C8_SDA_P12_1 = 0x8120C1,

    I2C9_SDA_P15_1 = 0x9120F1,

} I2C_SDA_Pin;

typedef enum
{
    I2C0_SCL_P00_2 = 0x00E002,
    I2C0_SCL_P01_0 = 0x00E010,

    I2C1_SCL_P18_2 = 0x112122,
    I2C1_SCL_P20_5 = 0x112145,  // (仅QFN176才有)

    I2C2_SCL_P14_2 = 0x2120E2,  // (仅QFN176才有)
    I2C2_SCL_P19_2 = 0x212132,

    I2C3_SCL_P13_2 = 0x3120D2,
    I2C3_SCL_P17_3 = 0x312113,

    I2C4_SCL_P06_2 = 0x412062,
    I2C4_SCL_P10_2 = 0x4120A2,

    I2C5_SCL_P04_2 = 0x512042,
    I2C5_SCL_P07_2 = 0x512072,

    I2C6_SCL_P03_2 = 0x612032,
    I2C6_SCL_P22_2 = 0x612162,

    I2C7_SCL_P00_1 = 0x712001,
    I2C7_SCL_P02_2 = 0x712022,
    I2C7_SCL_P23_2 = 0x712172,

    I2C8_SCL_P12_2 = 0x8120C2,

    I2C9_SCL_P15_2 = 0x9120F2,

} I2C_SCL_Pin;

/*
 * I2C通道号 枚举，注意SPI,UART,I2C共用SCB且独占
 * 所以SCBx[i2c_t] 初始化中检查 SCBx是否已经被占用
 */
typedef enum
{
  I2C0 = 0,
  I2C1,
  I2C2,
  I2C3,
  I2C4,
  I2C5,
  I2C6,
  I2C7,
  I2C8,
  I2C9
}i2c_t;



void LQ_I2C_Init_Config(I2C_SDA_Pin SDA_Pin, I2C_SCL_Pin SCL_Pin, uint32_t baudrate);
cy_en_scb_i2c_status_t LQ_I2C_MasterWrite(i2c_t i2c_x, uint8_t slaveAddr, uint8_t *buf, uint32_t len);
cy_en_scb_i2c_status_t LQ_I2C_MasterRead(i2c_t i2c_x, uint8_t slaveAddr, uint8_t *buf, uint32_t len);

cy_en_scb_i2c_status_t LQ_I2C_Read_NByte(i2c_t i2c_x, uint8_t slaveAddr, uint8_t reg, uint8_t *buf, uint32_t len);
cy_en_scb_i2c_status_t LQ_I2C_Write_NByte(i2c_t i2c_x, uint8_t slaveAddr, uint8_t reg, uint8_t *buf, uint32_t len);

/* 8位寄存器地址 + 8位数据 */
uint8_t LQ_I2C_WriteReg8(i2c_t i2c_x, uint8_t addr, uint8_t reg, uint8_t data);
uint8_t LQ_I2C_ReadReg8(i2c_t i2c_x, uint8_t addr, uint8_t reg);

/* 8位寄存器地址 + 16位数据 */
uint8_t LQ_I2C_WriteReg16(i2c_t i2c_x, uint8_t addr, uint8_t reg, uint16_t data);
uint16_t LQ_I2C_ReadReg16(i2c_t i2c_x, uint8_t addr, uint8_t reg);

/* 16位寄存器地址 + 8位数据 */
uint8_t LQ_I2C_WriteReg816(i2c_t i2c_x, uint8_t addr, uint16_t reg, uint8_t data);
uint8_t LQ_I2C_ReadReg816(i2c_t i2c_x, uint8_t addr, uint16_t reg);

/* 16位寄存器地址 + 16位数据 */
uint8_t LQ_I2C_WriteReg16_16(i2c_t i2c_x, uint8_t addr, uint16_t reg, uint16_t data);
uint16_t LQ_I2C_ReadReg16_16(i2c_t i2c_x, uint8_t addr, uint16_t reg);

/* 16位寄存器地址 + N字节数据 */
cy_en_scb_i2c_status_t LQ_I2C_Write_NByte16(i2c_t i2c_x, uint8_t slaveAddr, uint16_t reg, uint8_t *buf, uint32_t len);
cy_en_scb_i2c_status_t LQ_I2C_Read_NByte16(i2c_t i2c_x, uint8_t slaveAddr, uint16_t reg, uint8_t *buf, uint32_t len);

void Test_I2C(void);

#endif
