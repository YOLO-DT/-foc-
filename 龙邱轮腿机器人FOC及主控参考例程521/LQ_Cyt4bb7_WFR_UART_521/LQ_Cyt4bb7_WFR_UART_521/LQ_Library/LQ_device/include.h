/*******************************************************************************
 * @file                include.h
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

#ifndef __Include_H_
#define __Include_H_

/** 公共库 **/
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include "cy_project.h"
#include "cy_device_headers.h"
#include "Config.h"

/** 龙邱驱动库 **/
#include "LQ_ADC.h"
#include "LQ_counter.h"
#include "LQ_Delay.h"
#include "LQ_flash.h"
#include "LQ_GPIO.h"
#include "LQ_Hard_SPI.h"
#include "LQ_Hard_I2C.h"
#include "LQ_IPC.h"
#include "LQ_PWM.h"
#include "LQ_Soft_I2C.h"
#include "LQ_Soft_SPI.h"
#include "LQ_TIMER.h"
#include "LQ_UART.h"
#include "LQ_CAN.h"
#include "LQ_telecontrol.h"

/** 龙邱模块应用库 **/
#include "LQ_BLDC.h"
#include "LQ_encoder.h"
#include "LQ_GPS_BD.h"
#include "LQ_IIC_Gyro.h"
#include "LQ_key.h"
#include "LQ_LED.h"
#include "LQ_motor.h"
#include "LQ_OLED096.h"
#include "LQ_SBUS.h"
#include "LQ_TFT18.h"
#include "LQ_TFT2.h"
#include "LQ_I2C_VL53.h"
#include "LQ_CCD.h"
#include "LQ_MT9V034.h"
#include "LQ_IPSLCD.h"
#include "LQ_Font.h"
#include "LQ_SPI_Gyro.h"
#include "LQ_ICM42688.h"
#include "LQ_wls_config.h"
#include "LQ_Transfer_Image.h"
#include "LQ_CANFD.h"

/**用户库**/
#include "LQ_UTM.h"
#include "LQ_FOC_CAN.h"
#include "LQ_MahonyAHRS.h"
#include "LQ_IMU_driver.h"
#include "LQ_balance.h"
#include "LQ_FOC_motion.h"

 

#endif
