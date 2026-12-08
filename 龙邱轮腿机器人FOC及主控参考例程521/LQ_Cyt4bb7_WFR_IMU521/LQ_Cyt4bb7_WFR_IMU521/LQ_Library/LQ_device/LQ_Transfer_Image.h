/*******************************************************************************
 * @file                LQ_Transfer_Image.h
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

#ifndef _LQ_TRANSFER_IMAGE_H_
#define _LQ_TRANSFER_IMAGE_H_
#include "include.h"
#include "LQ_wls_config.h"

#define TR_SPI    (SPI9)
#define TR_CS     (P15_3)    //如果出现找不到15.3的报错，需要去LQ_GPIO.h里面添加 P15_3 = 0x0F3,
#define TR_SLE    (SPI9_SEL0_P15_3)                //随便填的SCB9_SEL0_P15_3 P19_1
#define TR_CLK    (SPI9_CLK_P15_2)
#define TR_MISO   (SPI9_MISO_P15_0)
#define TR_MOSI   (SPI9_MOSI_P15_1)

#define IO1        (WLS_WIFI_IO1)    //P14_5   配置模式引脚
#define IO2        (P14_4)    // 握手信号引脚

#define TR_IMG_W        188   // 图像宽度
#define TR_IMG_H        120   // 图像高度


#define TR_CS_H LQ_Pin_Write(TR_CS, 1)
#define TR_CS_L LQ_Pin_Write(TR_CS, 0)

#define TR_IO2 LQ_Pin_Read_In(IO2)

extern unsigned char FH[4];
extern unsigned char FE[4];

void TR_driver_init(void);
void IR_Write_byte_4000(unsigned char *dat);
void IR_Wirte_byte(unsigned char *dat, uint16_t len);

void TR_Write_Image(unsigned char high, unsigned char wide, unsigned char *dat);
void TR_Write_Image_Pixle(unsigned char height, unsigned char width, unsigned char *Pixle);
void Test_CAMERA_TR(void);

#endif
