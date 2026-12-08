/*******************************************************************************
 * @file                LQ_Soft_I2C.h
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
#ifndef __LQ_SOFT_I2C_X_H
#define __LQ_SOFT_I2C_X_H

#include "Config.h"
#include "LQ_GPIO.h"
#include "LQ_Soft_I2C.h"


/* 注意 IIC总线规定，IIC空闲时 SCL和SDA都为高电平 最好外部上拉（一定不能下拉） */
/* 模拟 IIC需要注意，IIC地址左移一位 例如MPU6050 模拟就是地址 0xD0 */

// 软件 I2C 配置结构体
typedef struct
{
    GPIO_Name_t    scl;    // 软件 I2C 时钟线
    GPIO_Name_t    sda;    // 软件 I2C 数据线
    uint8_t        addr;   // 设备地址
} Soft_I2C_cfg_t;

#define Soft_I2C_SCL_Out(n)     LQ_GPIO_Init_Config(n, GPIO_OUT_PP_UP)       /*!< SCL 输出模式 GPIO_OUT_PP_UP */
#define Soft_I2C_SDA_Out(n)     LQ_GPIO_Init_Config(n, GPIO_OUT_PP_UP)       /*!< SDA 输出模式 GPIO_OUT_STRONG */
#define Soft_I2C_SDA_In(n)      LQ_GPIO_Init_Config(n, GPIO_IN_HIGHZ)        /*!< SDA 输入模式 */

#define Soft_I2C_SCL_H(n)       LQ_Pin_Write(n, 1)                /*!< SCL 拉高 */
#define Soft_I2C_SCL_L(n)       LQ_Pin_Write(n, 0)                /*!< SCL 拉低 */

#define Soft_I2C_SDA_H(n)       LQ_Pin_Write(n, 1)                /*!< SDA 拉高 */
#define Soft_I2C_SDA_L(n)       LQ_Pin_Write(n, 0)                /*!< SDA 拉低 */

#define Soft_I2C_SDA_READ(n)    LQ_Pin_Read_In(n)                 /*!< 读取 SDA 状态 */

//========================================================================
//                            外部调用函数
//========================================================================

void soft_i2c_init(Soft_I2C_cfg_t *cfg);

uint8_t soft_i2c_read_byte   (Soft_I2C_cfg_t *cfg, uint8_t reg, uint8_t *buf);
uint8_t soft_i2c_read_n_byte (Soft_I2C_cfg_t *cfg, uint8_t reg, uint8_t *data_t, uint8_t length);

uint8_t soft_i2c_write_byte  (Soft_I2C_cfg_t *cfg, uint8_t reg, uint8_t  data_t);
uint8_t soft_i2c_write_n_byte(Soft_I2C_cfg_t *cfg, uint8_t reg, uint8_t *data_t, uint8_t length);

#endif

