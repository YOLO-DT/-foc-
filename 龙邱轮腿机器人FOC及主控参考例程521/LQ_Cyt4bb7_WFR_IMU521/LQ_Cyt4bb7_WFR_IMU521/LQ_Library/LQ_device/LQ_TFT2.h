/*******************************************************************************
 * @file                LQ_TFT2.h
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

#ifndef __LQ_TFT2_TFT2SPI_H__
#define __LQ_TFT2_TFT2SPI_H__

#include "stdint.h"
#include "Config.h"

#define TFT2_HARD_SPI    (0)  //使用硬件SPI则将其置1

#define TFT2SPI_DC    P07_4     // D/C管脚
#define TFT2SPI_RST   P07_5     // RESET管脚
//龙邱TFT2 SPI口模块管脚顺序
#if(0 == TFT2_HARD_SPI)
#define TFT2SPI_CS          P07_3     // CS管脚 默认拉低，可以不用
#define TFT2SPI_SCK         P07_2     // SPI SCK管脚
#define TFT2SPI_SDI         P07_1     // SPI MOSI管脚
#define TFT2SPI_CS_H    LQ_Pin_Write(TFT2SPI_CS, 1);   /*!< CS管脚 */
#define TFT2SPI_SCK_H   LQ_Pin_Write(TFT2SPI_SCK, 1);  /*!< SCL管脚 */
#define TFT2SPI_SDI_H   LQ_Pin_Write(TFT2SPI_SDI, 1);  /*!< SDI管脚 */
#define TFT2SPI_CS_L    LQ_Pin_Write(TFT2SPI_CS, 0);  /*!< CS管脚 */
#define TFT2SPI_SCK_L   LQ_Pin_Write(TFT2SPI_SCK, 0); /*!< SCL管脚 */
#define TFT2SPI_SDI_L   LQ_Pin_Write(TFT2SPI_SDI, 0); /*!< SDI管脚 */
#endif //使用硬件SPI则将其置1
#define TFT2_SPI        SPI5
#define TFT2_SCLK       SPI5_CLK_P07_2
#define TFT2_MISO       SPI5_MISO_P07_0
#define TFT2_MOSI       SPI5_MOSI_P07_1
#define TFT2_SEL0       SPI5_SEL0_P07_3

#define TFT2SPI_DC_H    LQ_Pin_Write(TFT2SPI_DC, 1);   /*!< DC管脚 */
#define TFT2SPI_DC_L    LQ_Pin_Write(TFT2SPI_DC, 0);   /*!< DC管脚 */
#define TFT2SPI_RST_H   LQ_Pin_Write(TFT2SPI_RST, 1);  /*!< RST管脚 */
#define TFT2SPI_RST_L   LQ_Pin_Write(TFT2SPI_RST, 0);  /*!< RST管脚 */

#define TFT20W           220
#define TFT20H           176

#ifdef  TFT200
#define u16RED		    0xf800
#define u16GREEN	    0x07e0
#define u16BLUE	        0x001f
#define u16PURPLE	    0xf81f
#define u16YELLOW	    0xffe0
#define u16CYAN	        0x07ff
#define u16ORANGE	    0xfc08
#define u16BLACK	    0x0000
#define u16WHITE	    0xffff
#endif

void TFT2SPI_Init(unsigned char type);

void TFT2SPI_Write_Cmd(unsigned char cmd);

void TFT2SPI_Write_Byte(unsigned char dat);

void TFT2SPI_Write_Word(unsigned short dat);

void TFT2SPI_Set_Pos(unsigned short xs,unsigned short ys,unsigned short xe,unsigned short ye);

void TFT2SPI_Fill_Area(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color);

void TFT2SPI_CLS(unsigned short color);

void TFT2SPI_Draw_Part(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);

void TFT2SPI_Draw_Rectangle(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);

void TFT2SPI_Draw_Circle(unsigned char x,unsigned char y,unsigned char r,unsigned short color_dat);

void TFT2SPI_Draw_Line(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);

void TFT2SPI_Draw_Dot(unsigned char x,unsigned char y,unsigned short color_dat);

void TFT2SPI_Show_Pic(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,const unsigned char *ppic);

void TFT2SPI_P6X8Str(unsigned char x, unsigned char y, char *s_dat,unsigned short word_color,unsigned short back_color);

void TFT2SPI_P8X8Str(unsigned char x, unsigned char y, char *s_dat,unsigned short word_color,unsigned short back_color);

void TFT2SPI_P8X16Str(unsigned char x, unsigned char y, char *s_dat,unsigned short word_color,unsigned short back_color);


void TFT2SPI_P16x16Str(unsigned char x, unsigned char y, unsigned char *s_dat,unsigned short word_color,unsigned short back_color);

void TFT2SPI_Show_Pic2(unsigned char xs,unsigned char ys,unsigned char w,unsigned char h,const unsigned char *ppic) ;

void TFT2SPI_Show_Battery_Icon(void);

void TFT2SPI_Show_Title(void);

void TFT2SPI_Show_Logo(unsigned char xs,unsigned char ys);

void TFT2SPI_Road(unsigned char high_start, unsigned char wide_start, unsigned char high, unsigned char wide, unsigned char *Pixle);

void TFT2SPI_BinRoad(unsigned char high_start, unsigned char wide_start, unsigned char high, unsigned char wide, unsigned char *Pixle);
void write_command(unsigned char LCD_Reg,uint16_t LCD_RegValue) ;

void Test_TFT2(void);


#endif /*SGP18T_ILI9163B.h*/
