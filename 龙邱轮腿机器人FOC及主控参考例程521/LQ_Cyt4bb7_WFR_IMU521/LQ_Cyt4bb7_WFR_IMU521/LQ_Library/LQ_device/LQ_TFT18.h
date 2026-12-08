/*******************************************************************************
 * @file                LQ_TFT18.h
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

#ifndef _LQ_TFT18_H_
#define _LQ_TFT18_H_

#include <stdio.h>
#include "stdint.h"
#include "Config.h"

/*******************接口定义******************************/

#define APP_LCD_WIDTH  LCD_WIDTH   //液晶屏宽度
#define APP_LCD_HEIGHT LCD_HEIGHT   //液晶屏高度


#define TFT_USE_QSPI        (0)      //使用硬件SPI则将其置1  软件SPI置0, 龙邱TFT显示屏接口仅适用软件SPI，标准屏幕接口可使用硬件SPI

//龙邱TFT SPI口模块管脚顺序
#define TFTSPI_DC     P07_7   //  D/C管脚
#define TFTSPI_RST    P07_3   //  RESET管脚

#if( 0 == TFT_USE_QSPI )
#define TFTSPI_CS     P07_2   //  CS管脚 默认拉低，可以不用
#define TFTSPI_SCK    P07_1   //  SPI SCK管脚
#define TFTSPI_SDI    P07_5   //  SPI MOSI管脚

#define TFTSPI_CS_H     LQ_Pin_Write(TFTSPI_CS, 1);      /*!< CS管脚 */
#define TFTSPI_SCK_H    LQ_Pin_Write(TFTSPI_SCK, 1);     /*!< SCL管脚 */
#define TFTSPI_SDI_H    LQ_Pin_Write(TFTSPI_SDI, 1);     /*!< SDI管脚 */
#define TFTSPI_CS_L     LQ_Pin_Write(TFTSPI_CS, 0);      /*!< CS管脚 */
#define TFTSPI_SCK_L    LQ_Pin_Write(TFTSPI_SCK, 0);     /*!< SCL管脚 */
#define TFTSPI_SDI_L    LQ_Pin_Write(TFTSPI_SDI, 0);     /*!< SDI管脚 */
#endif
#define TFTSPI_DC_L     LQ_Pin_Write(TFTSPI_DC, 0);      /*!< DC管脚 */
#define TFTSPI_RST_L    LQ_Pin_Write(TFTSPI_RST, 0);     /*!< RST管脚 */
#define TFTSPI_DC_H     LQ_Pin_Write(TFTSPI_DC,  1);     /*!< DC管脚 */
#define TFTSPI_RST_H    LQ_Pin_Write(TFTSPI_RST, 1);     /*!< RST管脚 */
//TFT屏幕宽高设置
#define TFT18W        162
#define TFT18H        132

#ifdef  TFT180
#define u16RED		    0xf800 //红色
#define u16GREEN	    0x07e0 //绿色
#define u16BLUE	        0x001f //蓝色
#define u16PURPLE	    0xf81f //紫色
#define u16YELLOW	    0xffe0 //黄色
#define u16CYAN	        0x07ff //蓝绿色
#define u16ORANGE	    0xfc08 //橙色
#define u16BLACK	    0x0000 //黑色
#define u16WHITE	    0xffff //白色
#endif //TFT18

void TFTSPI_Init(unsigned char type);
void TFTSPI_Write_Cmd(unsigned char cmd);
void TFTSPI_Write_Byte(unsigned char dat);
void TFTSPI_Write_Word(unsigned short dat);
void TFTSPI_Set_Pos(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye);
void TFTSPI_Fill_Area(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color);
void TFTSPI_CLS(unsigned short color);
void TFTSPI_Draw_Dot(unsigned char x,unsigned char y,unsigned short color_dat);
void TFTSPI_Draw_Part(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);
void TFTSPI_Draw_Rectangle(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);
void TFTSPI_Draw_Circle(unsigned char x,unsigned char y,unsigned char r,unsigned short color_dat);
void TFTSPI_Draw_Line(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);
void TFTSPI_Show_Pic(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,const unsigned char *ppic);
void TFTSPI_P6X8Str(unsigned char x, unsigned char y, char *s_dat,unsigned short word_color,unsigned short back_color);
void TFTSPI_P8X8Str(unsigned char x, unsigned char y, char *s_dat,unsigned short word_color,unsigned short back_color);
void TFTSPI_P8X16Str(unsigned char x, unsigned char y, char *s_dat,unsigned short word_color,unsigned short back_color);
void TFTSPI_P16x16Str(unsigned char x, unsigned char y, unsigned char *s_dat,unsigned short word_color,unsigned short back_color);
void TFTSPI_Show_Pic2(unsigned char xs,unsigned char ys,unsigned char w,unsigned char h,const unsigned char *ppic) ;
void TFTSPI_Show_Battery_Icon(void);
void TFTSPI_Show_Title(void);
void TFTSPI_Show_Logo(unsigned char xs,unsigned char ys);
void TFTSPI_Road( unsigned char wide_start, unsigned char high_start,unsigned char high, unsigned char wide, unsigned char *Pixle);
void TFTSPI_BinRoad( unsigned char wide_start, unsigned char high_start,unsigned char high, unsigned char wide, unsigned char *Pixle);
void TFTSPI_ShowBeacon(void );
void Test_TFT18(void);

extern volatile int test_num;

#endif /*SGP18T_ILI9163B.h*/
