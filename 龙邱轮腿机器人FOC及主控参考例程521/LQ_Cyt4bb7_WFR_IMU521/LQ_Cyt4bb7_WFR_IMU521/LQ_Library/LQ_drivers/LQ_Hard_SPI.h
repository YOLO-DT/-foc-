/*******************************************************************************
 * @file                LQ_Hard_SPI.h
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


#ifndef _LQ_HARD_SPI_H_
#define _LQ_HARD_SPI_H_

#include "stdint.h"
#include "system_cyt4bb.h"
#include "prot/cy_prot.h"
#include "gpio/cy_gpio.h"
#include "scb/cy_scb_common.h"
#include "scb/cy_scb_spi.h"
#include "sysclk/cy_sysclk.h"
#include "sysint/cy_sysint.h"
#include "syslib/cy_syslib.h"

/* 获取SPI对应GPIO 端口 */
#define SPI_GetModule(GPIO_NAME)  ((GPIO_NAME >>4)& 0xFF)
/* 获取SPI对应GPIO 引脚 */
#define SPI_GetIndex(GPIO_NAME)   ((GPIO_NAME>>0) & 0xF)
/* 获取SPI对应 复用 */
#define SPI_GetHsiom(GPIO_NAME)   ((GPIO_NAME>>12) & 0xFF)
/* 获取SPI对应 通道 */
#define SPI_GetChl(GPIO_NAME)     ((GPIO_NAME>>20) & 0xF)
/* 获取SPI使能脚 */
#define SPI_GetSEL(GPIO_NAME)     ((GPIO_NAME>>24) & 0xF)

#define  OVERSAMPLING    4ul    // 过采样因子  [4-16],与设置波特率有关


typedef enum
{
  SPI0_MISO_P00_0 = 0x01E000,

  SPI1_MISO_P18_0 = 0x113120,

  SPI2_MISO_P14_0 = 0x2110E0,
  SPI2_MISO_P19_0 = 0x211130,

  SPI3_MISO_P13_0 = 0x3150D0,
  SPI3_MISO_P18_1 = 0x315121,

  SPI4_MISO_P00_2 = 0x413002,
  SPI4_MISO_P06_0 = 0x413060,
  SPI4_MISO_P10_0 = 0x4130A0,

  SPI5_MISO_P04_0 = 0x513040,
  SPI5_MISO_P07_0 = 0x513070,

  SPI6_MISO_P03_0 = 0x613030,

  SPI7_MISO_P02_0 = 0x713020,

  SPI8_MISO_P12_0 = 0x8130C0,

  SPI9_MISO_P15_0 = 0x9130F0,

}gpio_spi_miso_t;

typedef enum
{
  SPI0_MOSI_P00_1 = 0x01E001,

  SPI1_MOSI_P18_1 = 0x113121,

  SPI2_MOSI_P14_1 = 0x2110E1,
  SPI2_MOSI_P19_1 = 0x211131,

  SPI3_MOSI_P13_1 = 0x3150D1,
  SPI3_MOSI_P18_2 = 0x315122,

  SPI4_MOSI_P00_3 = 0x413003,
  SPI4_MOSI_P06_1 = 0x413061,
  SPI4_MOSI_P10_1 = 0x4130A1,

  SPI5_MOSI_P04_1 = 0x513041,
  SPI5_MOSI_P07_1 = 0x513071,

  SPI6_MOSI_P03_1 = 0x613031,

  SPI7_MOSI_P02_1 = 0x713021,

  SPI8_MOSI_P12_1 = 0x8130C1,

  SPI9_MOSI_P15_1 = 0x9130F1,

}gpio_spi_mosi_t;

typedef enum
{
  SPI0_CLK_P00_2 = 0x01E002,

  SPI1_CLK_P18_2 = 0x113122,

  SPI2_CLK_P19_2 = 0x211132,

  SPI3_CLK_P13_2 = 0x3150D2,
  SPI3_CLK_P17_3 = 0x315113,
  SPI3_CLK_P18_3 = 0x315123,

  SPI4_CLK_P01_0 = 0x413010,
  SPI4_CLK_P06_2 = 0x413062,
  SPI4_CLK_P10_2 = 0x4130A2,

  SPI5_CLK_P07_2 = 0x513072,

  SPI6_CLK_P03_2 = 0x613032,

  SPI7_CLK_P02_2 = 0x713022,

  SPI8_CLK_P12_2 = 0x8130C2,

  SPI9_CLK_P15_2 = 0x9130F2,

}gpio_spi_clk_t;

typedef enum
{
  SPI0_SEL0_P00_3 = 0x001E003,
  SPI0_SEL1_P02_0 = 0x101E020,
  SPI0_SEL2_P02_1 = 0x201E021,
  SPI0_SEL3_P02_2 = 0x301E022,

  SPI1_SEL0_P18_3 = 0x0113123,
  SPI1_SEL1_P18_4 = 0x1113124,
  SPI1_SEL2_P18_5 = 0x2113125,
  SPI1_SEL3_P18_6 = 0x3113126,
  SPI1_SEL2_P21_5 = 0x2113155,

  SPI2_SEL0_P18_4 = 0x0211124,
  SPI2_SEL1_P14_4 = 0x12110E4,
  SPI2_SEL2_P14_5 = 0x22110E5,
  SPI2_SEL0_P19_3 = 0x0211133,
  SPI2_SEL1_P19_4 = 0x1211134,
  SPI2_SEL2_P20_0 = 0x2211140,

  SPI3_SEL0_P13_3 = 0x03150D3,
  SPI3_SEL0_P17_4 = 0x0315114,
  SPI3_SEL1_P13_4 = 0x13150D4,
  SPI3_SEL2_P13_5 = 0x23150D5,
  SPI3_SEL3_P13_6 = 0x33150D6,

  SPI4_SEL0_P01_1 = 0x0413011,
  SPI4_SEL0_P06_3 = 0x0413063,
  SPI4_SEL1_P06_4 = 0x1413064,
  SPI4_SEL0_P10_3 = 0x04130A3,
  SPI4_SEL1_P10_4 = 0x14130A4,
  SPI4_SEL2_P06_5 = 0x2413065,
  SPI4_SEL3_P06_6 = 0x3413066,

  SPI5_SEL0_P07_3 = 0x0513073,
  SPI5_SEL1_P07_4 = 0x1513074,
  SPI5_SEL2_P07_5 = 0x2513075,
  SPI5_SEL2_P05_0 = 0x2513050,
  SPI5_SEL3_P05_1 = 0x3513051,

  SPI6_SEL0_P03_3 = 0x0613033,
  SPI6_SEL1_P03_4 = 0x1613034,

  SPI7_SEL0_P02_3 = 0x0713023,
  SPI7_SEL1_P02_4 = 0x1713024,

  SPI8_SEL0_P12_3 = 0x08130C3,
  SPI8_SEL1_P12_4 = 0x18130C4,

  SPI9_SEL0_P15_3 = 0x09130F3,

}gpio_spi_sel_t;

typedef enum
{
  SPI0  = 0,
  SPI1 ,
  SPI2 ,
  SPI3 ,
  SPI4 ,
  SPI5 ,
  SPI6 ,
  SPI7 ,
  SPI8 ,
  SPI9 ,
  SPI10
}spi_t;

typedef enum
{
  SPI_MODE_0 = 0,
  SPI_MODE_1 = 1,
  SPI_MODE_2 = 2,
  SPI_MODE_3 = 3
}spi_mode_t;


/* LQ SPI初始化函数 */
void LQ_SPI_InitConfig(gpio_spi_clk_t CLK, gpio_spi_miso_t MISO, gpio_spi_mosi_t MOSI, gpio_spi_sel_t SEL, spi_mode_t spi_mode, uint32_t spi_rate);
uint32_t LQ_SPI_WriteArray(spi_t spi_x, void *txBuf, uint32_t len);
uint32_t LQ_SPI_ReadArray(spi_t spi_x, void *rxBuf, uint32_t len);
void SPI_delay_us(unsigned int Del);
void lq_spi_write_data(spi_t spi_x, uint8_t data);
uint8_t lq_spi_read_data(spi_t spi_x, uint8_t data);
void lq_spi_write_buff(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len);
void lq_spi_read_buff(spi_t spi_x, void *rxBuf, uint32_t len);

uint32_t LQ_SPI_Transfer(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len);
uint32_t LQ_SPI_TransferArray(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len);
void LQ_SPI_ReadWriteNbyte(spi_t spi_x, uint8_t *buf, uint8_t len);
/* 修改SPI数据位宽函数 */
void LQ_SPI_SetDataWidth(spi_t spi_x, uint8_t dataWidth);
/* 获取SPI数据位宽函数 */
uint8_t LQ_SPI_GetDataWidth(spi_t spi_x);

/* SPI寄存器读写函数 */
/* 8位寄存器地址 + 8位数据 */
void LQ_SPI_WriteReg8(spi_t spi_x, uint8_t reg, uint8_t data);
uint8_t LQ_SPI_ReadReg8(spi_t spi_x, uint8_t reg);

/* 8位寄存器地址 + 16位数据 */
void LQ_SPI_WriteReg16(spi_t spi_x, uint8_t reg, uint16_t data);
uint16_t LQ_SPI_ReadReg16(spi_t spi_x, uint8_t reg);

/* 16位寄存器地址 + 8位数据 */
void LQ_SPI_WriteReg8_8(spi_t spi_x, uint16_t reg, uint8_t data);
uint8_t LQ_SPI_ReadReg8_8(spi_t spi_x, uint16_t reg);

/* 16位寄存器地址 + 16位数据 */
void LQ_SPI_WriteReg16_16(spi_t spi_x, uint16_t reg, uint16_t data);
uint16_t LQ_SPI_ReadReg16_16(spi_t spi_x, uint16_t reg);
/* 16位寄存器地址 + 16位数据 16位数据位宽模式直接传输 */
void LQ_SPI_WriteReg16_16_Direct(spi_t spi_x, uint16_t reg, uint16_t data);
uint16_t LQ_SPI_ReadReg16_16_Direct(spi_t spi_x, uint16_t reg);



/**********************************************************************
函数名称：Cy_SCB_SPI_WriteArray
extern __STATIC_INLINE uint32_t Cy_SCB_SPI_WriteArray(volatile stc_SCB_t *base, void *txBuf, uint32_t size);
*将数据数组放入SPI TX FIFO。此函数返回在TX FIFO中放置了多少数据元素。
* base  ：  指向SPI SCB实例的指针。
* txBuf ：  指向要放入TX FIFO的数据的指针。大小由数据类型定义，数据类型取决于配置的TX数据宽度。
* size  ：  要传输的数据元素的数量。
*return：放置在TX FIFO中的数据元素的数量。
*注意：在主模式下，将数据写入TX FIFO会启动SPI转让。当处于从属模式时，不会开始将数据写入TX FIFO SPI传输。
*     数据加载在TX FIFO中，并将发送至主机应其要求。
* SPI接口是全双工的，因此会发生读写操作同时。对于每个数据元素，对于从 TX FIFO，一个传输到RX FIFO。
 *eg:  Cy_SCB_SPI_WriteArray(CY_SPI_SCB_TYPE,(void*)readData, 2);
*******************************************************************/


#endif
