/*******************************************************************************
 * @file                LQ_I2C_VL53.h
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
 * 4. 不提供任何担保，使用风险风险自负
 * 5. 完整协议文本请参见项目根目录 LICENSE 文件
 *
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026年5月02日
 *******************************************************************************/
#ifndef __LQ_IIC_VL53_H_
#define __LQ_IIC_VL53_H_


#define  VL53_HARD_I2C               (1)  // 1 使用硬件I2C ,0使用该软件I2c



#if(1 == VL53_HARD_I2C)

#define vl53_I2C_SCL                 (I2C8_SCL_P12_2)
#define VL53_I2Cx                    (I2C8)
#define vl53_I2C_SDA                 (I2C8_SDA_P12_1)

#else
#include "LQ_Soft_I2C.h"
#define vl53_I2C_SCL                 (P12_2)
#define vl53_I2C_SDA                 (P12_1)
#endif

/* VL53L0X 设备地址 (7位) */
#define VL53ADDR                    0x29    // 默认地址
#define VL53NEWADDR                 0x30    // VL53新地址

/* VL53L0X 寄存器地址 (16位) - VL53L0X协议使用16位寄存器索引 */
#define VL53L0X_REG_SYSRANGE_START                  0x0000
#define VL53L0X_REG_RESULT_INTERRUPT_STATUS         0x0013
#define VL53L0X_REG_RESULT_RANGE_STATUS             0x0014
#define VL53L0X_REG_RESULT_DIST                     0x001E
#define VL53L0X_REG_PRE_RANGE_CONFIG_VCSEL_PERIOD   0x0050
#define VL53L0X_REG_FINAL_RANGE_CONFIG_VCSEL_PERIOD 0x0070
#define VL53L0X_REG_I2C_SLAVE_DEVICE_ADDRESS        0x008A
#define VL53L0X_REG_IDENTIFICATION_MODEL_ID         0x00C0
#define VL53L0X_REG_IDENTIFICATION_REVISION_ID      0x00C2

/* VL53L0X 寄存器值 */
#define VL53L0X_SYSRANGE_MODE_CONTINUOUS            0x02    // 连续测量模式
#define VL53L0X_SYSRANGE_MODE_SINGLESHOT            0x01    // 单次测量模式

/* VL53L0X 设备标识 */
#define VL53L0X_MODEL_ID_EXPECTED                   0xEE    // MODEL_ID寄存器期望值


uint8_t  vl53_init(void);
uint16_t vl53_read_distance(void);
void     Test_vl53_l0x(void);
#endif


