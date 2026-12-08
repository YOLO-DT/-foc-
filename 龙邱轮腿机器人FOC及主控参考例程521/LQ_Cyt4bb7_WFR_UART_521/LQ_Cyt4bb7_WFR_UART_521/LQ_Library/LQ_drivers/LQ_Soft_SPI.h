/*******************************************************************************
 * @file                LQ_Soft_SPI.h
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

#ifndef __LQ_Soft_SPI_H_
#define __LQ_Soft_SPI_H_
#include "include.h"

// 软件 SPI 模式设置
typedef enum
{
    Soft_SPI_Mode_0 = 0x00,         // CPOL=0, CPHA=0 (时钟默认低电平，第一个跳变沿采样数据)
    Soft_SPI_Mode_1,                // CPOL=0, CPHA=1 (时钟默认低电平，第二个跳变沿采样数据)
    Soft_SPI_Mode_2,                // CPOL=1, CPHA=0 (时钟默认高电平，第一个跳变沿采样数据)
    Soft_SPI_Mode_3,                // CPOL=1, CPHA=1 (时钟默认高电平，第二个跳变沿采样数据)
} Soft_SPI_Mode_t;

// 软件 SPI 结构体，默认 8 位模式
typedef struct
{
    GPIO_Name_t        sck;            // 软件 SPI 时钟线
    GPIO_Name_t        miso;           // 软件 SPI 接收线
    GPIO_Name_t        mosi;           // 软件 SPI 发送线
    GPIO_Name_t        cs;             // 软件 SPI 片选线
    Soft_SPI_Mode_t    mode;           // 软件 SPI 模式
} Soft_SPI_cfg_t;

#define SOFT_SPI_MAX_TRANS_LEN      ( 64 )  // 软件 SPI 一次性最大传输长度

#define Soft_SPI_SCK_Out(n)         LQ_GPIO_Init_Config(n, GPIO_OUT_PP_UP);     /*!< SCL 输出模式 */
#define Soft_SPI_MISO_In(n)         LQ_GPIO_Init_Config(n, GPIO_IN_HIGHZ);      /*!< MISO 输入模式 */
#define Soft_SPI_MOSI_Out(n)        LQ_GPIO_Init_Config(n, GPIO_OUT_PP_UP);     /*!< MOSI 输出模式 */
#define Soft_SPI_CS_Out(n)          LQ_GPIO_Init_Config(n, GPIO_OUT_PP_UP);     /*!< CS 输出模式 */

#define Soft_SPI_SCK_H(n)           LQ_Pin_Write(n, 1)              /*!< SCK 拉高 */
#define Soft_SPI_SCK_L(n)           LQ_Pin_Write(n, 0)              /*!< SCK 拉低 */

#define Soft_SPI_MISO_READ(n)       LQ_Pin_Read_In(n)               /*!< MISO 读取 */

#define Soft_SPI_MOSI_H(n)          LQ_Pin_Write(n, 1)              /*!< MOSI 拉高 */
#define Soft_SPI_MOSI_L(n)          LQ_Pin_Write(n, 0)              /*!< MOSI 拉低 */

#define Soft_SPI_CS_H(n)            LQ_Pin_Write(n, 1)              /*!< CS 拉高 */
#define Soft_SPI_CS_L(n)            LQ_Pin_Write(n, 0)              /*!< CS 拉低 */

//========================================================================
//                            外部调用函数
//========================================================================

void soft_spi_init(Soft_SPI_cfg_t *cfg);

uint8_t  soft_spi_read_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg);
void soft_spi_read_n_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t *buf, uint16_t len);

void soft_spi_write_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t value);
void soft_spi_write_n_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t *buf, uint16_t len);


/* ================================= 以下为固定接口软件SPI ======================================*/

//         龙邱模块---------  单片机
#define Soft_SPI_SCK_PIN      P01_0     //SCK
#define Soft_SPI_MOSI_PIN     P00_3     //单片机MOSI接模块的--SDI
#define Soft_SPI_MISO_PIN     P00_2     //单片机MISO接模块的--SDO
#define Soft_SPI_CS_PIN       P01_1     //CS

#define Soft_SPI_SCK_OUT_H    LQ_Pin_Write(Soft_SPI_SCK_PIN, 1)        //配置输出高电平
#define Soft_SPI_SCK_OUT_L    LQ_Pin_Write(Soft_SPI_SCK_PIN, 0)        //配置输出低电平

#define Soft_SPI_MISO_IN      LQ_Pin_Read_In(Soft_SPI_MISO_PIN)            //读取引脚上的引脚状态
//#define Soft_SPI_MISO_IN      (GPIO_PRT0->unIN.u32Register& 0x04)            //读取引脚上的引脚状态

#define Soft_SPI_MOSI_OUT_H   LQ_Pin_Write(Soft_SPI_MOSI_PIN, 1)       //配置输出高电平
#define Soft_SPI_MOSI_OUT_L   LQ_Pin_Write(Soft_SPI_MOSI_PIN, 0)       //配置输出低电平

#define Soft_SPI_CS_OUT_H     LQ_Pin_Write(Soft_SPI_CS_PIN, 1)         //配置输出高电平
#define Soft_SPI_CS_OUT_L     LQ_Pin_Write(Soft_SPI_CS_PIN, 0)         //配置输出低电平

void Soft_SPI_Init(void);
void Soft_SPI_ReadWriteNbyte(unsigned char *lqbuff, unsigned char len);
void LQ_SPI_Read(unsigned char reg, unsigned short len, unsigned char* buf);
void LQ_SPI_Write(unsigned char reg, unsigned char value);
#endif


